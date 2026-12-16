#include "Pyramid_Game.h"
#include <iostream>
#include <limits>

// ==================== PyramidBoard ====================

PyramidBoard::PyramidBoard()
    : bgf::Board<char>(3, 5, FORBIDDEN) {
    board[0][2] = BLANK;
    for (int j = 1; j <= 3; ++j) board[1][j] = BLANK;
    for (int j = 0; j <= 4; ++j) board[2][j] = BLANK;
}

bool PyramidBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (sym != 'X' && sym != 'O') return false;
    // FORBIDDEN cells are != BLANK, so they are rejected here too
    if (!in_bounds(x, y) || board[x][y] != BLANK) return false;

    board[x][y] = sym;
    ++n_moves;
    return true;
}

bool PyramidBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();
    const int dx[4] = { 0, 1, 1, 1 };
    const int dy[4] = { 1, 0, 1, -1 };

    // Forbidden cells never equal 'X'/'O', so only lines fully inside the pyramid can match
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

bool PyramidBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 9 && !is_win(player);
}

std::vector<bgf::Move<char>> PyramidBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) moves.emplace_back(i, j, symbol);
        }
    }
    return moves;
}

// ==================== PyramidConsoleUI ====================

PyramidConsoleUI::PyramidConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

void PyramidConsoleUI::display_board_matrix(const std::vector<std::vector<char>>& matrix) const {
    if (matrix.empty() || matrix[0].empty()) return;

    int rows = static_cast<int>(matrix.size());
    int cols = static_cast<int>(matrix[0].size());

    std::cout << "\n   ";
    for (int j = 0; j < cols; ++j) std::cout << " " << j << "  ";
    std::cout << "\n";

    for (int i = 0; i < rows; ++i) {
        std::cout << i << "  ";
        for (int j = 0; j < cols; ++j) {
            if (matrix[i][j] == PyramidBoard::FORBIDDEN) std::cout << "    ";
            else std::cout << "[" << matrix[i][j] << "] ";
        }
        std::cout << "\n";
    }
    std::cout << std::endl;
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> PyramidConsoleUI::setup_players() {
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

std::optional<bgf::Move<char>> PyramidConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter x (0 to 2) and y (0 to 4): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 4) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter x between 0 and 2, y between 0 and 4: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}
