#pragma once

#include "../../framework/BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

/**
 * 4x4 Tic-Tac-Toe (piece-moving game)
 *  - Each player has 4 pieces. Start position:
 *        O X O X
 *        . . . .
 *        . . . .
 *        X O X O
 *  - A turn = move one of your pieces to an adjacent EMPTY cell (horizontal / vertical only).
 *  - Win: 3 of your pieces consecutive in a row, column or diagonal.
 *  - Draw: the opponent has no legal move (blocked), or MAX_MOVES moves were played.
 */
class FourByFourBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    static constexpr int MAX_MOVES = 100; // pieces can move forever, so we cap the game

    static char other(char s) { return s == 'X' ? 'O' : 'X'; }

public:
    FourByFourBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    // One move per (piece of symbol x adjacent empty cell); every move carries its origin
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class FourByFourConsoleUI : public bgf::ConsoleUI<char> {
public:
    FourByFourConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
