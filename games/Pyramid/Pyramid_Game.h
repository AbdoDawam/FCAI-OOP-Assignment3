#pragma once

#include "../../framework/BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

/**
 * Pyramid Tic-Tac-Toe
 *  - Represented as a 3x5 board, only 9 cells belong to the pyramid:
 *        row 0:      . . A . .        (col 2)
 *        row 1:      . B C D .        (cols 1..3)
 *        row 2:      E F G H I        (cols 0..4)
 *  - Cells outside the pyramid hold FORBIDDEN ('#') so update_board rejects them
 *    (they are neither BLANK nor playable) and get_valid_moves never returns them.
 *  - Win: 3 equal symbols in a line fully inside the pyramid
 *    (BCD, EFG, FGH, GHI, ACG, ADI, ABE).
 *  - Draw: all 9 cells filled with no winner.
 */
class PyramidBoard : public bgf::Board<char> {
public:
    static constexpr char BLANK = ' ';
    static constexpr char FORBIDDEN = '#';

    PyramidBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class PyramidConsoleUI : public bgf::ConsoleUI<char> {
public:
    PyramidConsoleUI();

    // Draws the board in a pyramid shape (cells outside the pyramid are not drawn)
    void display_board_matrix(const std::vector<std::vector<char>>& matrix) const override;

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
