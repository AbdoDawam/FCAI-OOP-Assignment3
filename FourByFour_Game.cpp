#include "FourByFour_Game.h"
#include <cstdlib>
#include <iostream>
#include <limits>

// ==================== FourByFourBoard ====================

FourByFourBoard::FourByFourBoard()
    : bgf::Board<char>(4, 4, BLANK) {
    const char top[4] = { 'O', 'X', 'O', 'X' };
    const char bottom[4] = { 'X', 'O', 'X', 'O' };
    for (int j = 0; j < 4; ++j) {
        board[0][j] = top[j];
        board[3][j] = bottom[j];
    }
}

bool FourByFourBoard::update_board(const bgf::Move<char>& move) {
    if (!move.has_origin()) return false;

    int x = move.get_x();
    int y = move.get_y();
    int fx = move.get_origin()->first;
    int fy = move.get_origin()->second;
    char sym = move.get_symbol();

    if (sym != 'X' && sym != 'O') return false;
    if (!in_bounds(x, y) || !in_bounds(fx, fy)) return false;
    if (board[fx][fy] != sym) return false;                      // must move your OWN piece
    if (board[x][y] != BLANK) return false;                      // destination must be empty
    if (std::abs(x - fx) + std::abs(y - fy) != 1) return false;  // adjacent, no diagonal / jump

    board[x][y] = sym;
    board[fx][fy] = BLANK;
    ++n_moves;
    return true;
}

bool FourByFourBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();
    const int dx[4] = { 0, 1, 1, 1 };
    const int dy[4] = { 1, 0, 1, -1 };

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] != s) continue;
            for (int d = 0; d < 4; ++d) {
                bool all = true;
                for (int k = 1; k <= 2 && all; ++k) {
                    int ni = i + dx[d] * k;
                    int nj = j + dy[d] * k;
                    if (!in_bounds(ni, nj) || board[ni][nj] != s) all = false;
                }
                if (all) return true;
            }
        }
    }
    return false;
}

bool FourByFourBoard::is_draw(const bgf::Player<char>& player) const {
    if (is_win(player)) return false;
    if (n_moves >= MAX_MOVES) return true;
    // the next player (opponent) is blocked and cannot move -> draw
    return get_valid_moves(other(player.get_symbol())).empty();
}

std::vector<bgf::Move<char>> FourByFourBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    const int dx[4] = { -1, 1, 0, 0 };
    const int dy[4] = { 0, 0, -1, 1 };

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] != symbol) continue;
            for (int d = 0; d < 4; ++d) {
                int ni = i + dx[d];
                int nj = j + dy[d];
                if (in_bounds(ni, nj) && board[ni][nj] == BLANK) {
                    moves.emplace_back(ni, nj, symbol, i, j);
                }
            }
        }
    }
    return moves;
}

// ==================== FourByFourConsoleUI ====================

FourByFourConsoleUI::FourByFourConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FourByFourConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        if (type == bgf::PlayerType::AI) {
            std::cout << "Smart AI is not available in this game. Using Random Computer instead.\n";
            type = bgf::PlayerType::RANDOM;
        }

        if (type == bgf::PlayerType::RANDOM)
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);

        return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
    };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>> FourByFourConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int fx, fy, tx, ty;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter from_x from_y to_x to_y (0 to 3): ";

    while (!(std::cin >> fx >> fy >> tx >> ty) ||
        fx < 0 || fx > 3 || fy < 0 || fy > 3 || tx < 0 || tx > 3 || ty < 0 || ty > 3) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter four numbers between 0 and 3: ";
    }

    return bgf::Move<char>(tx, ty, player.get_symbol(), fx, fy);
}
