#include "Diamond-Tic-Tac-Toe.h"
#include <cstdlib>
#include <iomanip>
#include <algorithm>
#include <iostream>
#include <limits>

using namespace std;

// ==================== DiamondBoard ====================

DiamondBoard::DiamondBoard()
    : bgf::Board<char>(N, N, BLANK) {
}

bool DiamondBoard::is_valid_cell(int row, int column) {
    return row >= 0 && row < N && column >= 0 && column < N &&
    abs(row - CENTER) + abs(column - CENTER) <= CENTER;
}

bool DiamondBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!is_valid_cell(x, y) || board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;
    return true;
}


bool DiamondBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();

    // horizontal, vertical, diagonal, anti-diagonal
    const int direction_row[4] = { 0, 1, 1,  1 };
    const int direction_column[4] = { 1, 0, 1, -1 };

    bool has3[4] = { false, false, false, false };
    bool has4[4] = { false, false, false, false };

    for (int direction = 0; direction < 4; ++direction) {
        for (int row = 0; row < N; ++row) {
            for (int column = 0; column < N; ++column) {
                for (int len = 3; len <= 4; ++len) {
                    bool ok = true;
                    for (int k = 0; k < len && ok; ++k) {
                        int rr = row + direction_row[direction] * k;
                        int cc = column + direction_column[direction] * k;
                        if (!is_valid_cell(rr, cc) || board[rr][cc] != s) ok = false;
                    }
                    if (ok) (len == 3 ? has3[direction] : has4[direction]) = true;
                }
            }
        }
    }

    // a line of 3 and a line of 4 in DIFFERENT directions
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j)
            if (i != j && has3[i] && has4[j]) return true;

    return false;
}

bool DiamondBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == VALID_CELLS && !is_win(player);
}

vector<bgf::Move<char>> DiamondBoard::get_valid_moves(char symbol) const {
    vector<bgf::Move<char>> moves;

    for (int i = 0; i < N; ++i) {
        for (int j = 0; j < N; ++j) {
            if (is_valid_cell(i, j) && board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

// ==================== DiamondConsoleUI ====================

DiamondConsoleUI::DiamondConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

array<shared_ptr<bgf::Player<char>>, 2> DiamondConsoleUI::setup_players() {
    auto create_player = [this](const string& label, char symbol) -> shared_ptr<bgf::Player<char>> {
        string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);
        while (type == bgf::PlayerType::AI) {
            cout << "Smart AI is unavailable. Please choose another option.\n";
            type = prompt_player_type(label);
        }

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
        };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

void DiamondConsoleUI::display_board_matrix(const vector<vector<char>>& matrix) const {
    int n = static_cast<int>(matrix.size());

    cout << "\n    ";
    for (int j = 0; j < n; ++j)
        cout << setw(cell_width + 1) << j;
    cout << "\n   " << string((cell_width + 2) * n, '-') << "\n";

    for (int i = 0; i < n; ++i) {
        cout << setw(2) << i << " |";
        for (int j = 0; j < n; ++j) {
            if (!DiamondBoard::is_valid_cell(i, j))
                cout << setw(cell_width) << ' ' << "  ";
            else if (matrix[i][j] == ' ')
                cout << setw(cell_width) << '.' << " |";
            else
                cout << setw(cell_width) << matrix[i][j] << " |";
        }
        cout << "\n   " << string((cell_width + 2) * n, '-') << "\n";
    }
    cout << endl;
}

optional<bgf::Move<char>> DiamondConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter x and y (0 to 6): ";

    while (!(cin >> x >> y) || x < 0 || x > 6 || y < 0 || y > 6) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid input. Please enter two numbers between 0 and 6: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}