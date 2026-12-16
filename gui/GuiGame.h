#pragma once

/**
 * GuiGame.h - the bridge between the board-game framework (bgf) and the Windows GUI.
 *
 * The window (Gui_Main.cpp) only knows the small, non-template GuiGame interface below.
 * Every game is wrapped by a GuiGame adapter (GameCatalog.cpp) that owns a normal
 * bgf::GameEngine<T> - so the rules, boards and players are the unchanged framework ones.
 *
 * This header contains NO Windows code.
 */

#include "../framework/BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <type_traits>
#include <vector>

// Who the human (always Player 1) plays against.
enum class Opponent {
    HUMAN,   // Player vs Player
    RANDOM,  // Player vs Computer (random moves)
    SMART    // Player vs Smart AI (only for games that have one)
};

// How one board cell should be drawn.
struct CellView {
    std::string text;       // what to write in the cell ("" = empty)
    bool visible = true;    // false = this cell is not part of the board (Diamond, Pyramid)
    bool selected = false;  // highlighted (e.g. the piece chosen in 4x4)
    bool hint = false;      // possible destination (e.g. 4x4)
    int  color = 0;         // 0 = neutral, 1 = player 1 colour, 2 = player 2 colour
};

// One button of the extra "palette" row (numbers in Numerical, letters in Word).
struct PaletteItem {
    std::string label;
    bool enabled = true;
    bool selected = false;
    int  color = 0;
};

// What the window needs from a running game.
class GuiGame {
public:
    virtual ~GuiGame() = default;

    // Board
    virtual int rows() const = 0;
    virtual int cols() const = 0;
    virtual CellView cell(int r, int c) const = 0;
    virtual bool column_mode() const { return false; } // hovering highlights the whole column

    // Input
    virtual void click_cell(int r, int c) = 0;
    virtual std::string palette_title() const { return ""; }
    virtual std::vector<PaletteItem> palette() const { return {}; }
    virtual void click_palette(int /*index*/) {}

    // Texts
    virtual std::string player_label(int index) const = 0;
    virtual std::string status() const = 0;
    virtual std::string hint() const { return ""; }
    virtual std::string extra_info() const { return ""; }

    // Flow
    virtual bool is_over() const = 0;
    virtual bool human_turn() const = 0;
    virtual bool computer_to_move() const = 0;
    virtual void step_computer() = 0;
};

// Static description of a game shown on the welcome screen.
struct GameInfo {
    const char* name;
    const char* tagline;
    const char* rules;
    bool has_smart_ai;
    std::unique_ptr<GuiGame>(*create)(Opponent opponent);
};

const std::vector<GameInfo>& game_catalog();

// Folder of the .exe - used to find dic.txt for the Word game.
void set_resource_dir(const std::string& dir);

// ------------------------------------------------------------------------------------
// Helpers shared by all adapters
// ------------------------------------------------------------------------------------

// Player 1 is always human. Player 2 depends on the chosen opponent.
// SmartT = the game's minimax player class, or void if the game has no Smart AI.
template <typename T, typename SmartT>
std::array<std::shared_ptr<bgf::Player<T>>, 2> make_players(
    Opponent opponent,
    const std::string& name1, T symbol1,
    const std::string& name2, T symbol2, const std::string& tag2) {

    auto p1 = std::make_shared<bgf::Player<T>>(name1, symbol1, bgf::PlayerType::HUMAN);
    std::shared_ptr<bgf::Player<T>> p2;

    if (opponent == Opponent::SMART) {
        if constexpr (!std::is_void_v<SmartT>) {
            p2 = std::make_shared<SmartT>("Smart AI (" + tag2 + ")", symbol2);
        }
        else {
            p2 = std::make_shared<bgf::RandomPlayer<T>>("Computer (" + tag2 + ")", symbol2);
        }
    }
    else if (opponent == Opponent::RANDOM) {
        p2 = std::make_shared<bgf::RandomPlayer<T>>("Computer (" + tag2 + ")", symbol2);
    }
    else {
        p2 = std::make_shared<bgf::Player<T>>(name2, symbol2, bgf::PlayerType::HUMAN);
    }
    return { p1, p2 };
}

// Common implementation on top of bgf::GameEngine<T> (GUI mode: no ConsoleUI, UI = nullptr).
template <typename T>
class GuiGameBase : public GuiGame {
protected:
    std::shared_ptr<bgf::Board<T>> board_;
    std::array<std::shared_ptr<bgf::Player<T>>, 2> players_;
    std::unique_ptr<bgf::GameEngine<T>> engine_;

    GuiGameBase(std::shared_ptr<bgf::Board<T>> board,
        std::array<std::shared_ptr<bgf::Player<T>>, 2> players)
        : board_(board), players_(players),
        engine_(std::make_unique<bgf::GameEngine<T>>(board, players, nullptr)) {
    }

    const bgf::Player<T>& current_player() const { return engine_->get_current_player(); }

    // ----- hooks for the games -----
    // Turn a click on cell (r, c) into a framework Move (or nothing).
    virtual std::optional<bgf::Move<T>> build_move(int r, int c) = 0;
    // Called after a move was accepted by the engine.
    virtual void after_move() {}
    virtual bool cell_visible(int /*r*/, int /*c*/) const { return true; }
    virtual int color_of(T value) const {
        if (value == players_[0]->get_symbol()) return 1;
        if (value == players_[1]->get_symbol()) return 2;
        return 0;
    }
    virtual std::string text_of(T value) const {
        if constexpr (std::is_same_v<T, char>) return value == ' ' ? "" : std::string(1, value);
        else return value == 0 ? "" : std::to_string(value);
    }

public:
    int rows() const override { return board_->get_rows(); }
    int cols() const override { return board_->get_columns(); }

    CellView cell(int r, int c) const override {
        CellView view;
        view.visible = cell_visible(r, c);
        if (!view.visible) return view;

        // get_display_matrix() lets games like Memory hide their marks
        T value = engine_->get_board().get_display_matrix()[r][c];
        view.text = text_of(value);
        view.color = color_of(value);
        return view;
    }

    void click_cell(int r, int c) override {
        if (!human_turn()) return;
        std::optional<bgf::Move<T>> move = build_move(r, c);
        if (move && engine_->submit_move(*move)) after_move();
    }

    std::string player_label(int index) const override { return players_[index]->get_name(); }

    std::string status() const override {
        if (is_over()) return engine_->get_status_message();
        return "Turn: " + current_player().get_name();
    }

    bool is_over() const override { return engine_->get_status() != bgf::GameStatus::IN_PROGRESS; }

    bool human_turn() const override {
        return !is_over() && current_player().get_type() == bgf::PlayerType::HUMAN;
    }

    bool computer_to_move() const override {
        return !is_over() && current_player().get_type() != bgf::PlayerType::HUMAN;
    }

    void step_computer() override { engine_->step_ai(); }
};
