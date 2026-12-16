#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <queue>
#include <string>
#include <vector>
#include <utility>

class InfinityXOBoard : public bgf::Board<char>
{
private:
    static constexpr char BLANK = ' ';
    std::queue<std::pair<int, int>> move_history;

public:
    InfinityXOBoard();

    bool update_board(const bgf::Move<char> &move) override;
    bool is_win(const bgf::Player<char> &player) const override;
    bool is_draw(const bgf::Player<char> &player) const override;

    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class InfinityXOConsoleUI : public bgf::ConsoleUI<char>
{
public:
    InfinityXOConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char> &player) override;
};