#pragma once

#include "../../framework/BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

/**
 * SUS: 3x3 grid. Player 1 always places 'S', Player 2 always places 'U'.
 * Every S-U-S line a move creates scores one point for the player who made it.
 * When the board is full the player with more points wins.
 *
 * Framework mapping (no framework changes needed):
 *   is_win(p)  -> board full and p has MORE points than the opponent
 *   is_lose(p) -> board full and p has FEWER points than the opponent
 *   is_draw(p) -> board full and points are equal
 */
class SusBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    static constexpr char S_SYMBOL = 'S';
    static constexpr char U_SYMBOL = 'U';

    int score_s = 0;
    int score_u = 0;

    // Number of S-U-S lines that pass through cell (x, y).
    int count_sus_through(int x, int y) const;
    bool is_full() const;

public:
    SusBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

    int get_score(char symbol) const;
};

class SusMinimaxPlayer : public bgf::Player<char> {
private:
    char opponent_symbol() const;
    int minimax(SusBoard& sim_board, bool is_maximizing) const;

public:
    SusMinimaxPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

class SusConsoleUI : public bgf::ConsoleUI<char> {
private:
    const SusBoard* score_board = nullptr; // optional, only used to print scores

public:
    SusConsoleUI();

    void attach_board(const SusBoard* board) { score_board = board; }

    void display_board_matrix(const std::vector<std::vector<char>>& matrix) const override;
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
