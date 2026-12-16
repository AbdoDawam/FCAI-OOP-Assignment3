#include "Four-in-a-row.h"
#include <iostream>
#include <limits>

FourInARowBoard::FourInARowBoard()
    : bgf::Board<char>(6, 7, BLANK) {
}

int FourInARowBoard::landing_row(int column) const {
    if (column < 0 || column >= columns) return -1;
    for (int r = rows - 1; r >= 0; --r) {
        if (board[r][column] == BLANK) return r;
    }
    return -1;
}

bool FourInARowBoard::update_board(const bgf::Move<char>& move) {
    int column = move.get_y();
    int row = landing_row(column);
    if (row == -1) return false;

    board[row][column] = move.get_symbol();
    ++n_moves;
    return true;
}

bool FourInARowBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();
    const int dr[4] = { 0, 1, 1,  1 };
    const int dc[4] = { 1, 0, 1, -1 };

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (board[r][c] != s) continue;
            for (int d = 0; d < 4; ++d) {
                bool ok = true;
                for (int k = 1; k < 4 && ok; ++k) {
                    int rr = r + dr[d] * k;
                    int cc = c + dc[d] * k;
                    if (!in_bounds(rr, cc) || board[rr][cc] != s) ok = false;
                }
                if (ok) return true;
            }
        }
    }
    return false;
}

bool FourInARowBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == rows * columns && !is_win(player);
}

std::vector<bgf::Move<char>> FourInARowBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve(columns);

    for (int c = 0; c < columns; ++c) {
        int r = landing_row(c);
        if (r != -1) {
            moves.emplace_back(r, c, symbol);
        }
    }
    return moves;
}

FourInARowConsoleUI::FourInARowConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FourInARowConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);
        while (type == bgf::PlayerType::AI) {
            std::cout << "Smart AI is unavailable. Please choose another option.\n";
            type = prompt_player_type(label);
        }

        if (type == bgf::PlayerType::RANDOM) {
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        }
        return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
    };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>> FourInARowConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int column;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter column (0 to 6): ";

    while (!(std::cin >> column) || column < 0 || column > 6) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter a column between 0 and 6: ";
    }

    return bgf::Move<char>(0, column, player.get_symbol());
}
