/**
 * Gui_Main.cpp - the Windows (Win32 + GDI) window that combines all the games.
 *
 * Screens
 *   WELCOME : title + one card per game
 *   GAME    : board, side panel (turn / scores / rules), Menu and Restart buttons
 * Modals (drawn on top of the current screen)
 *   MODE      : after choosing a game -> Player vs Player / Computer / Smart AI (if the game has one)
 *   GAME_OVER : result + Play Again / Main Menu / View Board
 *
 * The window never touches a board directly - it only talks to the GuiGame interface
 * (GuiGame.h). Everything is painted by hand into one back buffer; while painting, every
 * clickable thing registers a "hit region", and mouse clicks are matched against those regions.
 */

#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "GuiGame.h"

#include <algorithm>
#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace {

// ============================== constants ==============================

const int W = 960;   // client area
const int H = 660;
const UINT_PTR TIMER_COMPUTER = 1;
const UINT COMPUTER_DELAY_MS = 450;

const COLORREF C_NONE = 0xFFFFFFFF;                 // "no border"
const COLORREF C_BG = RGB(20, 24, 38);
const COLORREF C_PANEL = RGB(31, 37, 58);
const COLORREF C_CARD = RGB(36, 43, 68);
const COLORREF C_CARD_HOT = RGB(52, 62, 98);
const COLORREF C_BORDER = RGB(58, 68, 104);
const COLORREF C_ACCENT = RGB(99, 132, 255);
const COLORREF C_TEXT = RGB(236, 239, 250);
const COLORREF C_MUTED = RGB(146, 155, 184);
const COLORREF C_DISABLED = RGB(86, 95, 125);
const COLORREF C_P1 = RGB(255, 107, 107);
const COLORREF C_P2 = RGB(77, 208, 225);
const COLORREF C_GOLD = RGB(255, 200, 70);
const COLORREF C_GREEN = RGB(90, 200, 140);
const COLORREF C_CELL = RGB(44, 52, 82);
const COLORREF C_CELL_HOT = RGB(68, 80, 124);

enum Action {
    ACT_PICK_GAME,   // a = game index
    ACT_MODE,        // a = Opponent
    ACT_CANCEL,      // close the mode modal
    ACT_CELL,        // a = row, b = column
    ACT_PALETTE,     // a = palette index
    ACT_RESTART,
    ACT_MENU,
    ACT_VIEW_BOARD   // close the game-over modal
};

enum class Screen { WELCOME, GAME };
enum class Modal { NONE, MODE, GAME_OVER };

struct Hit {
    RECT rc;
    int action;
    int a;
    int b;
};

// ============================== state ==============================

Screen g_screen = Screen::WELCOME;
Modal g_modal = Modal::NONE;
int g_pending = -1;                    // game picked on the welcome screen (waiting for a mode)
int g_current = -1;                    // game that is running
Opponent g_opponent = Opponent::HUMAN;
std::unique_ptr<GuiGame> g_game;
bool g_over_shown = false;

std::vector<Hit> g_hits;               // filled while painting
int g_hover = -1;                      // index into g_hits under the mouse
POINT g_mouse = { -1, -1 };
bool g_tracking = false;

HDC g_mem = nullptr;                   // back buffer
HBITMAP g_dib = nullptr;
uint32_t* g_pixels = nullptr;

// ============================== drawing helpers ==============================

RECT R(int l, int t, int r, int b) { RECT rc = { l, t, r, b }; return rc; }

HFONT font(int px, bool bold) {
    static std::map<int, HFONT> cache;
    int key = px * 2 + (bold ? 1 : 0);
    auto it = cache.find(key);
    if (it != cache.end()) return it->second;
    HFONT f = CreateFontA(-px, 0, 0, 0, bold ? FW_BOLD : FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
        DEFAULT_PITCH | FF_SWISS, "Segoe UI");
    cache[key] = f;
    return f;
}

void draw_text(HDC dc, const std::string& text, RECT rc, int px, bool bold, COLORREF color, UINT format) {
    SelectObject(dc, font(px, bold));
    SetTextColor(dc, color);
    DrawTextA(dc, text.c_str(), -1, &rc, format);
}

void round_box(HDC dc, RECT rc, int radius, COLORREF fill, COLORREF border, int border_width = 1) {
    HBRUSH brush = CreateSolidBrush(fill);
    HPEN pen = (border == C_NONE) ? (HPEN)GetStockObject(NULL_PEN) : CreatePen(PS_SOLID, border_width, border);
    HGDIOBJ old_brush = SelectObject(dc, brush);
    HGDIOBJ old_pen = SelectObject(dc, pen);
    RoundRect(dc, rc.left, rc.top, rc.right, rc.bottom, radius * 2, radius * 2);
    SelectObject(dc, old_brush);
    SelectObject(dc, old_pen);
    DeleteObject(brush);
    if (border != C_NONE) DeleteObject(pen);
}

void disc(HDC dc, int cx, int cy, int radius, COLORREF fill, COLORREF border = C_NONE) {
    HBRUSH brush = CreateSolidBrush(fill);
    HPEN pen = (border == C_NONE) ? (HPEN)GetStockObject(NULL_PEN) : CreatePen(PS_SOLID, 2, border);
    HGDIOBJ old_brush = SelectObject(dc, brush);
    HGDIOBJ old_pen = SelectObject(dc, pen);
    Ellipse(dc, cx - radius, cy - radius, cx + radius, cy + radius);
    SelectObject(dc, old_brush);
    SelectObject(dc, old_pen);
    DeleteObject(brush);
    if (border != C_NONE) DeleteObject(pen);
}

int add_hit(RECT rc, int action, int a = 0, int b = 0) {
    g_hits.push_back({ rc, action, a, b });
    return static_cast<int>(g_hits.size()) - 1;
}

bool is_hot(const RECT& rc) { return PtInRect(&rc, g_mouse) != 0; }

COLORREF player_color(int color_index) {
    if (color_index == 1) return C_P1;
    if (color_index == 2) return C_P2;
    return C_TEXT;
}

void draw_button(HDC dc, RECT rc, const std::string& label, int action, int a = 0, bool primary = false) {
    bool hot = is_hot(rc);
    COLORREF fill = primary ? (hot ? RGB(125, 154, 255) : C_ACCENT) : (hot ? C_CARD_HOT : C_CARD);
    round_box(dc, rc, 10, fill, primary ? C_NONE : C_BORDER);
    draw_text(dc, label, rc, 17, true, C_TEXT, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    add_hit(rc, action, a);
}

std::string opponent_text(Opponent o) {
    if (o == Opponent::SMART) return "Player vs Smart AI";
    if (o == Opponent::RANDOM) return "Player vs Computer";
    return "Player vs Player";
}

// ============================== welcome screen ==============================

void draw_welcome(HDC dc) {
    draw_text(dc, "XO Board Games", R(0, 30, W, 100), 48, true, C_TEXT, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    draw_text(dc, "Welcome! Pick a game to start playing", R(0, 98, W, 132), 20, false, C_MUTED,
        DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    // thin accent line under the title
    round_box(dc, R(W / 2 - 40, 138, W / 2 + 40, 142), 2, C_ACCENT, C_NONE);

    const std::vector<GameInfo>& games = game_catalog();
    const int columns = 4, card_w = 210, card_h = 140, gap_x = 20, gap_y = 18;
    const int left = (W - (columns * card_w + (columns - 1) * gap_x)) / 2;
    const int top = 162;

    for (size_t i = 0; i < games.size(); ++i) {
        int row = static_cast<int>(i) / columns;
        int col = static_cast<int>(i) % columns;
        RECT rc = R(left + col * (card_w + gap_x), top + row * (card_h + gap_y),
            left + col * (card_w + gap_x) + card_w, top + row * (card_h + gap_y) + card_h);
        bool hot = is_hot(rc);

        round_box(dc, rc, 14, hot ? C_CARD_HOT : C_CARD, hot ? C_ACCENT : C_BORDER, hot ? 2 : 1);

        // number badge
        disc(dc, rc.left + 28, rc.top + 28, 14, C_ACCENT);
        draw_text(dc, std::to_string(i + 1), R(rc.left + 14, rc.top + 14, rc.left + 42, rc.top + 42), 15, true, C_TEXT,
            DT_CENTER | DT_VCENTER | DT_SINGLELINE);

        draw_text(dc, games[i].name, R(rc.left + 14, rc.top + 48, rc.right - 12, rc.top + 82), 16, true, C_TEXT, DT_WORDBREAK);
        draw_text(dc, games[i].tagline, R(rc.left + 14, rc.top + 84, rc.right - 12, rc.bottom - 10), 13, false, C_MUTED, DT_WORDBREAK);

        if (games[i].has_smart_ai) {
            RECT pill = R(rc.right - 92, rc.top + 14, rc.right - 12, rc.top + 36);
            round_box(dc, pill, 11, RGB(40, 90, 70), C_NONE);
            draw_text(dc, "Smart AI", pill, 12, true, C_GREEN, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        }

        add_hit(rc, ACT_PICK_GAME, static_cast<int>(i));
    }

    draw_text(dc, "Click a game, then choose who you want to play against",
        R(0, H - 34, W, H - 8), 14, false, C_MUTED, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}

// ============================== game screen ==============================

void draw_side_panel(HDC dc, const GameInfo& info) {
    RECT p = R(660, 70, W - 20, H - 20);
    round_box(dc, p, 14, C_PANEL, C_BORDER);

    const int x = p.left + 18;
    const int w = p.right - p.left - 36;
    const int y0 = p.top;

    draw_text(dc, "MODE", R(x, y0 + 14, x + w, y0 + 32), 12, true, C_MUTED, DT_SINGLELINE);
    draw_text(dc, opponent_text(g_opponent), R(x, y0 + 32, x + w, y0 + 58), 19, true, C_TEXT, DT_SINGLELINE);

    draw_text(dc, "PLAYERS", R(x, y0 + 72, x + w, y0 + 90), 12, true, C_MUTED, DT_SINGLELINE);
    for (int i = 0; i < 2; ++i) {
        int y = y0 + 94 + i * 26;
        disc(dc, x + 8, y + 11, 7, i == 0 ? C_P1 : C_P2);
        draw_text(dc, g_game->player_label(i), R(x + 24, y, x + w, y + 24), 15, false, C_TEXT,
            DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS);
    }

    bool over = g_game->is_over();
    draw_text(dc, g_game->status(), R(x, y0 + 156, x + w, y0 + 222), 22, true, over ? C_GOLD : C_TEXT, DT_WORDBREAK);

    std::string hint = g_game->computer_to_move() ? "The computer is thinking..." : (over ? "Game over." : g_game->hint());
    draw_text(dc, hint, R(x, y0 + 226, x + w, y0 + 296), 15, false, C_MUTED, DT_WORDBREAK);

    draw_text(dc, g_game->extra_info(), R(x, y0 + 298, x + w, y0 + 338), 16, true, C_GOLD, DT_WORDBREAK);

    draw_text(dc, "HOW TO PLAY", R(x, y0 + 346, x + w, y0 + 364), 12, true, C_MUTED, DT_SINGLELINE);
    draw_text(dc, info.rules, R(x, y0 + 366, x + w, p.bottom - 12), 14, false, C_TEXT, DT_WORDBREAK);
}

void draw_palette(HDC dc, const std::vector<PaletteItem>& items, int area_left, int area_width, int top) {
    if (items.empty()) return;

    const int per_row = items.size() <= 9 ? static_cast<int>(items.size()) : 13;
    const int size = items.size() <= 9 ? 52 : 40;
    const int gap = 6;

    draw_text(dc, g_game->palette_title(), R(area_left, top, area_left + area_width, top + 22), 14, true, C_MUTED,
        DT_CENTER | DT_SINGLELINE);

    for (size_t i = 0; i < items.size(); ++i) {
        int row = static_cast<int>(i) / per_row;
        int col = static_cast<int>(i) % per_row;
        int in_row = std::min(per_row, static_cast<int>(items.size()) - row * per_row);
        int start_x = area_left + (area_width - (in_row * size + (in_row - 1) * gap)) / 2;

        RECT rc = R(start_x + col * (size + gap), top + 26 + row * (size + gap),
            start_x + col * (size + gap) + size, top + 26 + row * (size + gap) + size);
        const PaletteItem& item = items[i];

        COLORREF fill = item.selected ? C_ACCENT : (item.enabled ? (is_hot(rc) ? C_CELL_HOT : C_CELL) : C_PANEL);
        COLORREF text = item.selected ? RGB(255, 255, 255) : (item.enabled ? player_color(item.color) : C_DISABLED);
        round_box(dc, rc, 8, fill, item.selected ? C_GOLD : C_NONE, 2);
        draw_text(dc, item.label, rc, size / 2, true, text, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

        if (item.enabled) add_hit(rc, ACT_PALETTE, static_cast<int>(i));
    }
}

void draw_game(HDC dc) {
    const GameInfo& info = game_catalog()[g_current];

    draw_button(dc, R(20, 14, 130, 54), "< Menu", ACT_MENU);
    draw_button(dc, R(W - 130, 14, W - 20, 54), "Restart", ACT_RESTART);
    draw_text(dc, info.name, R(150, 10, W - 150, 58), 28, true, C_TEXT, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    const int rows = g_game->rows();
    const int cols = g_game->cols();
    const std::vector<PaletteItem> palette = g_game->palette();

    const int area_l = 20, area_t = 70, area_w = 620, area_h = H - 70 - 20;
    int palette_h = 0;
    if (!palette.empty()) {
        int per_row = palette.size() <= 9 ? static_cast<int>(palette.size()) : 13;
        int size = palette.size() <= 9 ? 52 : 40;
        int palette_rows = (static_cast<int>(palette.size()) + per_row - 1) / per_row;
        palette_h = 26 + palette_rows * (size + 6) + 10;
    }

    const int board_area_h = area_h - palette_h;
    const int cell = std::min(std::min(area_w / cols, board_area_h / rows), 110);
    const int board_w = cell * cols, board_h = cell * rows;
    const int bx = area_l + (area_w - board_w) / 2;
    const int by = area_t + (board_area_h - board_h) / 2;

    const bool can_click = (g_modal == Modal::NONE) && g_game->human_turn();

    // which cell / column is under the mouse?
    int hover_r = -1, hover_c = -1;
    for (int r = 0; r < rows; ++r)
        for (int c = 0; c < cols; ++c) {
            RECT rc = R(bx + c * cell, by + r * cell, bx + (c + 1) * cell, by + (r + 1) * cell);
            if (is_hot(rc) && g_game->cell(r, c).visible) { hover_r = r; hover_c = c; }
        }

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            CellView v = g_game->cell(r, c);
            if (!v.visible) continue;

            RECT full = R(bx + c * cell, by + r * cell, bx + (c + 1) * cell, by + (r + 1) * cell);
            bool hovered = can_click && (g_game->column_mode() ? (c == hover_c) : (r == hover_r && c == hover_c));

            int pad = std::max(3, cell / 18);
            RECT rc = R(full.left + pad, full.top + pad, full.right - pad, full.bottom - pad);
            COLORREF border = v.selected ? C_GOLD : (v.hint ? C_GREEN : C_NONE);
            round_box(dc, rc, std::max(6, cell / 9), hovered ? C_CELL_HOT : C_CELL, border, v.selected ? 4 : 3);

            if (!v.text.empty()) {
                draw_text(dc, v.text, rc, std::max(14, cell / 2), true, player_color(v.color),
                    DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            }
            else if (v.hint) {
                disc(dc, (rc.left + rc.right) / 2, (rc.top + rc.bottom) / 2, std::max(5, cell / 10), C_GREEN);
            }

            if (can_click) add_hit(full, ACT_CELL, r, c);
        }
    }

    draw_palette(dc, palette, area_l, area_w, area_t + board_area_h + 4);
    draw_side_panel(dc, info);
}

// ============================== modals ==============================

void darken_back_buffer() {
    for (int i = 0; i < W * H; ++i) {
        uint32_t p = g_pixels[i];
        g_pixels[i] = (p >> 1) & 0x007F7F7F;
    }
}

void draw_option(HDC dc, RECT rc, const std::string& title, const std::string& description, int action, int a) {
    bool hot = is_hot(rc);
    round_box(dc, rc, 12, hot ? C_CARD_HOT : C_CARD, hot ? C_ACCENT : C_BORDER, hot ? 2 : 1);
    draw_text(dc, title, R(rc.left + 20, rc.top + 8, rc.right - 12, rc.top + 36), 19, true, C_TEXT, DT_SINGLELINE);
    draw_text(dc, description, R(rc.left + 20, rc.top + 36, rc.right - 12, rc.bottom - 6), 14, false, C_MUTED, DT_SINGLELINE);
    add_hit(rc, action, a);
}

void draw_mode_modal(HDC dc) {
    const GameInfo& info = game_catalog()[g_pending];
    const int options = info.has_smart_ai ? 3 : 2;

    const int pw = 520;
    const int ph = 130 + options * 76 + 64;
    RECT panel = R((W - pw) / 2, (H - ph) / 2, (W + pw) / 2, (H + ph) / 2);
    round_box(dc, panel, 18, C_PANEL, C_ACCENT, 2);

    draw_text(dc, "Choose a mode", R(panel.left, panel.top + 18, panel.right, panel.top + 56), 26, true, C_TEXT,
        DT_CENTER | DT_SINGLELINE);
    draw_text(dc, info.name, R(panel.left, panel.top + 58, panel.right, panel.top + 88), 18, true, C_ACCENT,
        DT_CENTER | DT_SINGLELINE);

    int y = panel.top + 112;
    const int x1 = panel.left + 30, x2 = panel.right - 30;

    draw_option(dc, R(x1, y, x2, y + 64), "Player vs Player", "Two people play on this computer",
        ACT_MODE, static_cast<int>(Opponent::HUMAN));
    y += 76;
    draw_option(dc, R(x1, y, x2, y + 64), "Player vs Computer", "You play against a computer that picks random moves",
        ACT_MODE, static_cast<int>(Opponent::RANDOM));
    y += 76;
    if (info.has_smart_ai) {
        draw_option(dc, R(x1, y, x2, y + 64), "Player vs Smart AI", "You play against a computer that plans its moves ahead",
            ACT_MODE, static_cast<int>(Opponent::SMART));
        y += 76;
    }

    draw_button(dc, R(panel.left + (pw - 140) / 2, y + 4, panel.left + (pw + 140) / 2, y + 44), "Cancel", ACT_CANCEL);
}

void draw_game_over_modal(HDC dc) {
    const int pw = 540, ph = 240;
    RECT panel = R((W - pw) / 2, (H - ph) / 2, (W + pw) / 2, (H + ph) / 2);
    round_box(dc, panel, 18, C_PANEL, C_GOLD, 2);

    draw_text(dc, "GAME OVER", R(panel.left, panel.top + 20, panel.right, panel.top + 44), 14, true, C_MUTED,
        DT_CENTER | DT_SINGLELINE);
    draw_text(dc, g_game->status(), R(panel.left + 20, panel.top + 50, panel.right - 20, panel.top + 130), 32, true, C_GOLD,
        DT_CENTER | DT_VCENTER | DT_WORDBREAK);

    int y = panel.top + 160;
    int x = panel.left + 30;
    draw_button(dc, R(x, y, x + 150, y + 52), "Play Again", ACT_RESTART, 0, true);
    draw_button(dc, R(x + 165, y, x + 315, y + 52), "Main Menu", ACT_MENU);
    draw_button(dc, R(x + 330, y, x + 480, y + 52), "View Board", ACT_VIEW_BOARD);
}

// ============================== painting ==============================

void paint(HDC target) {
    g_hits.clear();

    HBRUSH bg = CreateSolidBrush(C_BG);
    RECT all = R(0, 0, W, H);
    FillRect(g_mem, &all, bg);
    DeleteObject(bg);
    SetBkMode(g_mem, TRANSPARENT);

    if (g_screen == Screen::WELCOME) draw_welcome(g_mem);
    else if (g_game) draw_game(g_mem);

    if (g_modal != Modal::NONE) {
        darken_back_buffer();
        g_hits.clear();   // only the modal can be clicked now
        if (g_modal == Modal::MODE) draw_mode_modal(g_mem);
        else if (g_game) draw_game_over_modal(g_mem);
    }

    BitBlt(target, 0, 0, W, H, g_mem, 0, 0, SRCCOPY);
}

// ============================== logic ==============================

void repaint(HWND hwnd) { InvalidateRect(hwnd, nullptr, FALSE); }

int find_hit(POINT pt) {
    for (int i = static_cast<int>(g_hits.size()) - 1; i >= 0; --i)
        if (PtInRect(&g_hits[i].rc, pt)) return i;
    return -1;
}

void start_game(int index, Opponent opponent) {
    g_current = index;
    g_opponent = opponent;
    g_game = game_catalog()[index].create(opponent);
    g_screen = Screen::GAME;
    g_modal = Modal::NONE;
    g_over_shown = false;
}

void go_to_menu() {
    g_game.reset();
    g_current = -1;
    g_pending = -1;
    g_screen = Screen::WELCOME;
    g_modal = Modal::NONE;
}

void check_game_over() {
    if (g_game && g_game->is_over() && !g_over_shown) {
        g_over_shown = true;
        g_modal = Modal::GAME_OVER;
    }
}

void handle_click(const Hit& hit) {
    switch (hit.action) {
    case ACT_PICK_GAME:
        g_pending = hit.a;
        g_modal = Modal::MODE;
        break;
    case ACT_MODE:
        start_game(g_pending, static_cast<Opponent>(hit.a));
        break;
    case ACT_CANCEL:
        g_modal = Modal::NONE;
        g_pending = -1;
        break;
    case ACT_CELL:
        if (g_game) { g_game->click_cell(hit.a, hit.b); check_game_over(); }
        break;
    case ACT_PALETTE:
        if (g_game) g_game->click_palette(hit.a);
        break;
    case ACT_RESTART:
        start_game(g_current, g_opponent);
        break;
    case ACT_MENU:
        go_to_menu();
        break;
    case ACT_VIEW_BOARD:
        g_modal = Modal::NONE;
        break;
    }
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE: {
        BITMAPINFO bi = {};
        bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bi.bmiHeader.biWidth = W;
        bi.bmiHeader.biHeight = -H;          // top-down
        bi.bmiHeader.biPlanes = 1;
        bi.bmiHeader.biBitCount = 32;
        bi.bmiHeader.biCompression = BI_RGB;
        g_dib = CreateDIBSection(nullptr, &bi, DIB_RGB_COLORS, reinterpret_cast<void**>(&g_pixels), nullptr, 0);
        g_mem = CreateCompatibleDC(nullptr);
        SelectObject(g_mem, g_dib);
        SetTimer(hwnd, TIMER_COMPUTER, COMPUTER_DELAY_MS, nullptr);
        return 0;
    }

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hwnd, &ps);
        paint(dc);
        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_ERASEBKGND:
        return 1;

    case WM_MOUSEMOVE: {
        g_mouse.x = static_cast<short>(LOWORD(lParam));
        g_mouse.y = static_cast<short>(HIWORD(lParam));
        if (!g_tracking) {
            TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, hwnd, 0 };
            TrackMouseEvent(&tme);
            g_tracking = true;
        }
        g_hover = find_hit(g_mouse);
        repaint(hwnd);
        return 0;
    }

    case WM_MOUSELEAVE:
        g_tracking = false;
        g_mouse.x = g_mouse.y = -1;
        g_hover = -1;
        repaint(hwnd);
        return 0;

    case WM_SETCURSOR:
        if (LOWORD(lParam) == HTCLIENT) {
            SetCursor(LoadCursor(nullptr, g_hover >= 0 ? IDC_HAND : IDC_ARROW));
            return TRUE;
        }
        break;

    case WM_LBUTTONDOWN: {
        POINT pt = { static_cast<short>(LOWORD(lParam)), static_cast<short>(HIWORD(lParam)) };
        int index = find_hit(pt);
        if (index >= 0) {
            Hit hit = g_hits[index];     // copy: handling the click may rebuild the list
            handle_click(hit);
            g_hover = -1;
            repaint(hwnd);
        }
        return 0;
    }

    case WM_KEYDOWN:
        if (wParam == VK_ESCAPE && g_modal == Modal::MODE) {
            g_modal = Modal::NONE;
            repaint(hwnd);
        }
        return 0;

    case WM_TIMER:
        if (wParam == TIMER_COMPUTER && g_screen == Screen::GAME && g_modal == Modal::NONE
            && g_game && g_game->computer_to_move()) {
            g_game->step_computer();
            check_game_over();
            repaint(hwnd);
        }
        return 0;

    case WM_DESTROY:
        KillTimer(hwnd, TIMER_COMPUTER);
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

} // namespace

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    // folder of the .exe (used to find dic.txt for the Word game)
    char path[MAX_PATH] = {};
    GetModuleFileNameA(nullptr, path, MAX_PATH);
    std::string dir = path;
    size_t slash = dir.find_last_of("\\/");
    set_resource_dir(slash == std::string::npos ? "." : dir.substr(0, slash));

    WNDCLASSA wc = {};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = "XOBoardGamesWindow";
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    RegisterClassA(&wc);

    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    RECT frame = R(0, 0, W, H);
    AdjustWindowRect(&frame, style, FALSE);

    HWND hwnd = CreateWindowA("XOBoardGamesWindow", "XO Board Games", style,
        CW_USEDEFAULT, CW_USEDEFAULT, frame.right - frame.left, frame.bottom - frame.top,
        nullptr, nullptr, hInstance, nullptr);

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessageA(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    return 0;
}
