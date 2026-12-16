/**
 * GameCatalog.cpp - one small GuiGame adapter per game + the list shown on the welcome screen.
 *
 * Nothing in /games or /framework is changed: every adapter just creates the game's own
 * Board class (and its Smart AI player, when it has one) and feeds it Moves through
 * bgf::GameEngine, exactly like the old XO-Windows.cpp did.
 *
 * To add a new game to the GUI:
 *   1. include its header,
 *   2. write an adapter (usually a one-liner using ClassicGame<YourBoard, YourSmartPlayerOrVoid>),
 *   3. add one entry to game_catalog().
 */

#include "GuiGame.h"

#include "../games/XO/XO_Game.h"
#include "../games/Misere/Misere-Tic-Tac-Toe.h"
#include "../games/Diamond/Diamond-Tic-Tac-Toe.h"
#include "../games/SUS/SUS-Tic-Tac-Toe.h"
#include "../games/FourInARow/Four-in-a-row.h"
#include "../games/FourByFour/FourByFour_Game.h"
#include "../games/FiveByFive/FiveByFiveXO.h"
#include "../games/Infinity/InfinityXO.h"
#include "../games/Memory/Memory-tic-tac-toe.h"
#include "../games/Numerical/Numerical_Game.h"
#include "../games/Pyramid/Pyramid_Game.h"
#include "../games/WordXO/WordXO.h"

#include <cstdlib>
#include <fstream>

namespace {

std::string g_resource_dir = ".";

// Looks for the Word game's dictionary next to the .exe, then one folder up, then in the current folder.
std::string find_dictionary() {
    const std::string candidates[] = {
        g_resource_dir + "/dic.txt",
        g_resource_dir + "/../dic.txt",
        "dic.txt",
        "../dic.txt"
    };
    for (const std::string& path : candidates) {
        std::ifstream file(path);
        if (file.good()) return path;
    }
    return "";
}

// ------------------------------------------------------------------------------------
// Games where a click on a cell simply places the current player's mark
// ------------------------------------------------------------------------------------

template <typename BoardT, typename SmartT = void>
class ClassicGame : public GuiGameBase<char> {
public:
    ClassicGame(Opponent opponent, const std::string& name1, char sym1,
        const std::string& name2, char sym2, const std::string& tag2)
        : GuiGameBase<char>(std::make_shared<BoardT>(),
            make_players<char, SmartT>(opponent, name1, sym1, name2, sym2, tag2)) {
    }

    std::string hint() const override { return "Click an empty cell to place your mark."; }

protected:
    std::optional<bgf::Move<char>> build_move(int r, int c) override {
        return bgf::Move<char>(r, c, current_player().get_symbol());
    }
};

// Standard X / O games
template <typename BoardT, typename SmartT = void>
std::unique_ptr<GuiGame> make_xo(Opponent opponent) {
    return std::make_unique<ClassicGame<BoardT, SmartT>>(opponent, "Player X", 'X', "Player O", 'O', "O");
}

// Diamond: the 7x7 matrix only uses the diamond-shaped cells
class DiamondGame : public ClassicGame<DiamondBoard> {
public:
    explicit DiamondGame(Opponent o) : ClassicGame<DiamondBoard>(o, "Player X", 'X', "Player O", 'O', "O") {}
protected:
    bool cell_visible(int r, int c) const override { return DiamondBoard::is_valid_cell(r, c); }
};

// Pyramid: cells outside the pyramid hold FORBIDDEN
class PyramidGame : public ClassicGame<PyramidBoard> {
public:
    explicit PyramidGame(Opponent o) : ClassicGame<PyramidBoard>(o, "Player X", 'X', "Player O", 'O', "O") {}
protected:
    bool cell_visible(int r, int c) const override { return board_->get_cell(r, c) != PyramidBoard::FORBIDDEN; }
};

// Memory: hidden marks come back from get_display_matrix() as '#'
class MemoryGame : public ClassicGame<MemoryBoard> {
public:
    explicit MemoryGame(Opponent o) : ClassicGame<MemoryBoard>(o, "Player X", 'X', "Player O", 'O', "O") {}
    std::string hint() const override { return "Marks are hidden (?) - remember who played where!"; }
protected:
    std::string text_of(char value) const override {
        if (value == '#') return "?";
        return value == ' ' ? "" : std::string(1, value);
    }
};

// SUS: Player 1 = 'S', Player 2 = 'U', shows both scores
class SusGame : public ClassicGame<SusBoard, SusMinimaxPlayer> {
public:
    explicit SusGame(Opponent o) : ClassicGame<SusBoard, SusMinimaxPlayer>(o, "Player S", 'S', "Player U", 'U', "U") {}
    std::string hint() const override { return "Click an empty cell to place your letter."; }
    std::string extra_info() const override {
        const SusBoard& b = static_cast<const SusBoard&>(engine_->get_board());
        return "Score   S: " + std::to_string(b.get_score('S')) + "    U: " + std::to_string(b.get_score('U'));
    }
};

// Four-in-a-row: the player only chooses a column, the board drops the mark
class FourInARowGame : public ClassicGame<FourInARowBoard, FourInARowMinimaxPlayer> {
public:
    explicit FourInARowGame(Opponent o)
        : ClassicGame<FourInARowBoard, FourInARowMinimaxPlayer>(o, "Player X", 'X', "Player O", 'O', "O") {}
    bool column_mode() const override { return true; }
    std::string hint() const override { return "Click a column - your X or O is placed in the lowest free cell."; }
protected:
    std::optional<bgf::Move<char>> build_move(int /*r*/, int c) override {
        return bgf::Move<char>(0, c, current_player().get_symbol()); // row is chosen by the board
    }
};

// ------------------------------------------------------------------------------------
// 4x4: move one of your pieces to an adjacent empty cell (two clicks: piece, destination)
// ------------------------------------------------------------------------------------

class FourByFourGame : public GuiGameBase<char> {
private:
    int sel_r_ = -1;
    int sel_c_ = -1;

public:
    explicit FourByFourGame(Opponent o)
        : GuiGameBase<char>(std::make_shared<FourByFourBoard>(),
            make_players<char, void>(o, "Player X", 'X', "Player O", 'O', "O")) {
    }

    CellView cell(int r, int c) const override {
        CellView view = GuiGameBase<char>::cell(r, c);
        if (human_turn() && sel_r_ >= 0) {
            if (r == sel_r_ && c == sel_c_) view.selected = true;
            else if (std::abs(r - sel_r_) + std::abs(c - sel_c_) == 1 && board_->get_cell(r, c) == ' ') view.hint = true;
        }
        return view;
    }

    std::string hint() const override {
        if (sel_r_ < 0) return "Click one of your pieces.";
        return "Click a highlighted neighbour cell to move there (click the piece again to cancel).";
    }

protected:
    std::optional<bgf::Move<char>> build_move(int r, int c) override {
        char mine = current_player().get_symbol();
        char value = board_->get_cell(r, c);

        if (value == mine) {                       // choose / change / cancel the piece
            if (r == sel_r_ && c == sel_c_) sel_r_ = sel_c_ = -1;
            else { sel_r_ = r; sel_c_ = c; }
            return std::nullopt;
        }
        if (sel_r_ >= 0 && value == ' ') {         // destination
            return bgf::Move<char>(r, c, mine, sel_r_, sel_c_);
        }
        return std::nullopt;
    }

    void after_move() override { sel_r_ = sel_c_ = -1; }
};

// ------------------------------------------------------------------------------------
// Numerical: pick a number from the palette, then click a cell (board holds ints)
// ------------------------------------------------------------------------------------

class NumericalGame : public GuiGameBase<int> {
private:
    int selected_ = 0;

    bool is_used(int number) const {
        const auto& m = board_->get_board_matrix();
        for (const auto& row : m)
            for (int v : row)
                if (v == number) return true;
        return false;
    }

public:
    explicit NumericalGame(Opponent o)
        : GuiGameBase<int>(std::make_shared<NumericalBoard>(),
            make_players<int, void>(o, "Player 1 (odd)", 1, "Player 2 (even)", 2, "even")) {
    }

    std::string palette_title() const override { return "Your numbers"; }

    std::vector<PaletteItem> palette() const override {
        std::vector<PaletteItem> items;
        for (int n = 1; n <= 9; ++n) {
            PaletteItem item;
            item.label = std::to_string(n);
            item.color = (n % 2 == 1) ? 1 : 2;
            item.selected = (selected_ == n);
            item.enabled = human_turn() && !is_used(n) && (n % 2 == current_player().get_symbol() % 2);
            items.push_back(item);
        }
        return items;
    }

    void click_palette(int index) override {
        std::vector<PaletteItem> items = palette();
        if (index >= 0 && index < static_cast<int>(items.size()) && items[index].enabled) selected_ = index + 1;
    }

    std::string hint() const override {
        if (selected_ == 0) return "Pick one of your numbers below, then click an empty cell.";
        return "Number " + std::to_string(selected_) + " selected - click an empty cell.";
    }

protected:
    int color_of(int value) const override { return value == 0 ? 0 : (value % 2 == 1 ? 1 : 2); }

    std::optional<bgf::Move<int>> build_move(int r, int c) override {
        if (selected_ == 0) return std::nullopt;
        return bgf::Move<int>(r, c, selected_);
    }

    void after_move() override { selected_ = 0; }
};

// ------------------------------------------------------------------------------------
// Word: pick a letter from the palette, then click a cell
// ------------------------------------------------------------------------------------

class WordGame : public GuiGameBase<char> {
private:
    char selected_ = 0;
    bool dictionary_found_;

    static std::shared_ptr<bgf::Board<char>> make_board() {
        std::string path = find_dictionary();
        if (path.empty()) path = "dic.txt"; // the board prints a warning and plays without words
        return std::make_shared<WordXOBoard>(path);
    }

public:
    explicit WordGame(Opponent o)
        : GuiGameBase<char>(make_board(),
            make_players<char, void>(o, "Player 1", '1', "Player 2", '2', "2")),
        dictionary_found_(!find_dictionary().empty()) {
    }

    std::string palette_title() const override { return "Choose a letter"; }

    std::vector<PaletteItem> palette() const override {
        std::vector<PaletteItem> items;
        for (char ch = 'A'; ch <= 'Z'; ++ch) {
            PaletteItem item;
            item.label = std::string(1, ch);
            item.selected = (selected_ == ch);
            item.enabled = human_turn();
            items.push_back(item);
        }
        return items;
    }

    void click_palette(int index) override {
        if (human_turn() && index >= 0 && index < 26) selected_ = static_cast<char>('A' + index);
    }

    std::string hint() const override {
        if (selected_ == 0) return "Pick a letter below, then click an empty cell.";
        return std::string("Letter ") + selected_ + " selected - click an empty cell.";
    }

    std::string extra_info() const override {
        return dictionary_found_ ? "" : "Warning: dic.txt was not found - no word can win!";
    }

protected:
    int color_of(char) const override { return 0; }

    std::optional<bgf::Move<char>> build_move(int r, int c) override {
        if (selected_ == 0) return std::nullopt;
        return bgf::Move<char>(r, c, selected_);
    }

    void after_move() override { selected_ = 0; }
};

// Small factory helpers (captureless -> usable as plain function pointers)
std::unique_ptr<GuiGame> create_diamond(Opponent o)    { return std::make_unique<DiamondGame>(o); }
std::unique_ptr<GuiGame> create_pyramid(Opponent o)    { return std::make_unique<PyramidGame>(o); }
std::unique_ptr<GuiGame> create_memory(Opponent o)     { return std::make_unique<MemoryGame>(o); }
std::unique_ptr<GuiGame> create_sus(Opponent o)        { return std::make_unique<SusGame>(o); }
std::unique_ptr<GuiGame> create_four_row(Opponent o)   { return std::make_unique<FourInARowGame>(o); }
std::unique_ptr<GuiGame> create_four_four(Opponent o)  { return std::make_unique<FourByFourGame>(o); }
std::unique_ptr<GuiGame> create_numerical(Opponent o)  { return std::make_unique<NumericalGame>(o); }
std::unique_ptr<GuiGame> create_word(Opponent o)       { return std::make_unique<WordGame>(o); }

} // namespace

void set_resource_dir(const std::string& dir) { g_resource_dir = dir; }

const std::vector<GameInfo>& game_catalog() {
    static const std::vector<GameInfo> games = {
        { "Classic X-O", "3x3  -  three in a row",
          "Take turns placing X and O. The first player to get three of their marks in a row, "
          "column or diagonal wins. A full board with no line is a draw.",
          true, make_xo<XOBoard, XOMinimaxPlayer> },

        { "Misere Tic-Tac-Toe", "3x3  -  avoid three in a row",
          "Like X-O, but reversed: if you make three of your marks in a row you LOSE. "
          "If the board fills up without anyone being forced to, it is a draw.",
          false, make_xo<MisereBoard> },

        { "Diamond Tic-Tac-Toe", "7x7 diamond  -  a line of 3 and a line of 4",
          "The board is a diamond of 25 cells. Win by making a line of 3 AND a line of 4 of your "
          "marks at the same time, in two different directions.",
          false, create_diamond },

        { "SUS", "3x3  -  score S-U-S lines",
          "Player 1 always places S and Player 2 always places U. Every time you create an "
          "S-U-S line you score a point. When the board is full, the highest score wins.",
          true, create_sus },

        { "Four in a Row", "6x7  -  connect four",
          "Choose a column and your mark (X or O) is placed in the lowest free cell. "
          "The first player to connect four marks horizontally, vertically or diagonally wins.",
          true, create_four_row },

        { "4x4 Tic-Tac-Toe", "4x4  -  slide your pieces",
          "Each player has four pieces. On your turn move one of your pieces one step (up, down, left "
          "or right) to an empty cell. Make three of your pieces in a row to win.",
          false, create_four_four },

        { "5x5 Tic-Tac-Toe", "5x5  -  count the lines",
          "Players fill 24 of the 25 cells. Every line of three of your marks (any direction) is a "
          "point. The player with more lines wins.",
          false, make_xo<FiveByFiveBoard> },

        { "Infinity Tic-Tac-Toe", "3x3  -  old marks disappear",
          "Like X-O, but only the 6 newest marks stay on the board: when someone places a 7th mark "
          "the oldest one vanishes. First to get three in a row wins - there are no draws.",
          false, make_xo<InfinityXOBoard> },

        { "Memory Tic-Tac-Toe", "3x3  -  hidden marks",
          "Like X-O, but placed marks are hidden behind a ?. Remember where everybody played! "
          "The board is revealed when the game ends.",
          false, create_memory },

        { "Numerical Tic-Tac-Toe", "3x3  -  make a line that sums to 15",
          "Player 1 uses the odd numbers (1,3,5,7,9), Player 2 the even numbers (2,4,6,8). Each number "
          "can be used once. Pick a number, then a cell. First to make a line summing to 15 wins.",
          false, create_numerical },

        { "Pyramid Tic-Tac-Toe", "pyramid  -  three in a row",
          "The board is a pyramid of 9 cells. Make three of your marks in a straight line "
          "inside the pyramid to win.",
          false, create_pyramid },

        { "Word Tic-Tac-Toe", "3x3  -  spell a 3-letter word",
          "Choose any letter and place it. Whoever completes a valid 3-letter English word "
          "(row, column or diagonal) wins.",
          false, create_word },
    };
    return games;
}
