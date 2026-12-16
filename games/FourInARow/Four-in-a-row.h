#pragma once

#include "../../framework/BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

/**
 * Four-in-a-row: 6 rows x 7 columns. Pieces "fall" to the lowest empty row of a column.
 *
 * Move convention: only the COLUMN matters. update_board() uses move.get_y() as the
 * column and drops the piece itself; move.get_x() is ignored. (get_valid_moves()
 * still reports the real landing row in x.)
 */
class FourInARowBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    static constexpr int ROWS = 6;
    static constexpr int COLS = 7;

public:
    FourInARowBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

    // Lowest empty row in a column, or -1 if the column is full / invalid.
    int landing_row(int column) const;
};

/**
 * Depth-limited minimax with alpha-beta pruning (a full search of 6x7 is too large).
 */
class FourInARowMinimaxPlayer : public bgf::Player<char> {
private:
    static constexpr int SEARCH_DEPTH = 6;

    bgf::Player<char> opponent_probe;

    char opponent_symbol() const;
    int evaluate(const bgf::Board<char>& sim_board) const;
    int search(bgf::Board<char>& sim_board, int depth, int ply,
        int alpha, int beta, bool is_maximizing) const;
    std::vector<bgf::Move<char>> ordered_moves(const bgf::Board<char>& sim_board, char symbol) const;

public:
    FourInARowMinimaxPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

class FourInARowConsoleUI : public bgf::ConsoleUI<char> {
public:
    FourInARowConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
