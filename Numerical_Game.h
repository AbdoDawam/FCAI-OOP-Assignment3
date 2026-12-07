#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

/**
 * Numerical Tic-Tac-Toe (3x3)
 *  - T = int, the cell holds the number placed in it (0 = blank).
 *  - Player 1 uses odd numbers (1,3,5,7,9), Player 2 uses even numbers (2,4,6,8).
 *  - Each number can be used only once.
 *  - Win: a full line (row/column/diagonal) of 3 numbers whose sum is 15.
 *
 * Symbol convention:
 *  - Player symbol: 1 for the odd player, 2 for the even player
 *    (the parity of the symbol = the parity of the numbers the player may place).
 *  - Move symbol: the actual number being placed (1..9).
 */
class NumericalBoard : public bgf::Board<int> {
private:
    static constexpr int BLANK = 0;
    std::array<bool, 10> used{}; // used[n] == true if number n is already on the board

public:
    NumericalBoard();

    bool update_board(const bgf::Move<int>& move) override;
    bool is_win(const bgf::Player<int>& player) const override;
    bool is_draw(const bgf::Player<int>& player) const override;

    // Used by RandomPlayer: all (cell, unused number with the symbol's parity) pairs
    std::vector<bgf::Move<int>> get_valid_moves(int symbol) const override;
};

class NumericalConsoleUI : public bgf::ConsoleUI<int> {
public:
    NumericalConsoleUI();

    // Shows blank cells as '.' instead of 0
    void display_board_matrix(const std::vector<std::vector<int>>& matrix) const override;

    std::array<std::shared_ptr<bgf::Player<int>>, 2> setup_players() override;
    std::optional<bgf::Move<int>> get_human_move(const bgf::Player<int>& player) override;
};
