#pragma once

#include "../../framework/BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>
using namespace std;

class NumericalBoard : public bgf::Board<int> {
private:
    static constexpr int BLANK = 0;
    array<bool, 10> used{};

public:
    NumericalBoard();

    bool update_board(const bgf::Move<int>& move) override;
    bool is_win(const bgf::Player<int>& player) const override;
    bool is_draw(const bgf::Player<int>& player) const override;

    vector<bgf::Move<int>> get_valid_moves(int symbol) const override;
};

class NumericalConsoleUI : public bgf::ConsoleUI<int> {
public:
    NumericalConsoleUI();

    // Shows blank cells as '.' instead of 0
    void display_board_matrix(const vector<vector<int>>& matrix) const override;

    array<shared_ptr<bgf::Player<int>>, 2> setup_players() override;
    optional<bgf::Move<int>> get_human_move(const bgf::Player<int>& player) override;
};