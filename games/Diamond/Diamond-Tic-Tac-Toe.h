#pragma once
 
#include "../../framework/BoardGame_Framework.h" // Your bgf header
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

using namespace std;

class DiamondBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    static constexpr int N = 7;
    static constexpr int CENTER = 3;
    static constexpr int VALID_CELLS = 25;

public:
    DiamondBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    static bool is_valid_cell(int row, int column);

    vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class DiamondConsoleUI : public bgf::ConsoleUI<char> {
public:
    DiamondConsoleUI();
    void display_board_matrix(const vector<vector<char>>& matrix) const override;
    array<shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};