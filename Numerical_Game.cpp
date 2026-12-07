#include "Numerical_Game.h"
#include <iomanip>
#include <iostream>
#include <limits>

// ==================== NumericalBoard ====================

NumericalBoard::NumericalBoard()
    : bgf::Board<int>(3, 3, BLANK) {
}

bool NumericalBoard::update_board(const bgf::Move<int>& move) {
    int x = move.get_x();
    int y = move.get_y();
    int num = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK) return false; // out of bounds / occupied
    if (num < 1 || num > 9) return false;                       // not a valid number
    if (used[num]) return false;                                // number already used

    // Player 1 plays when n_moves is even -> odd numbers; Player 2 -> even numbers
    bool odd_turn = (n_moves % 2 == 0);
    if ((num % 2 == 1) != odd_turn) return false;

    board[x][y] = num;
    used[num] = true;
    ++n_moves;
    return true;
}

bool NumericalBoard::is_win(const bgf::Player<int>&) const {
    auto line15 = [this](int a, int b, int c, int d, int e, int f) {
        int p = board[a][b], q = board[c][d], r = board[e][f];
        // all three cells must be filled (blank = 0 must not take part in a sum)
        return p != BLANK && q != BLANK && r != BLANK && p + q + r == 15;
    };

    for (int i = 0; i < 3; ++i) {
        if (line15(i, 0, i, 1, i, 2) || line15(0, i, 1, i, 2, i)) return true;
    }
    return line15(0, 0, 1, 1, 2, 2) || line15(0, 2, 1, 1, 2, 0);
}

bool NumericalBoard::is_draw(const bgf::Player<int>& player) const {
    return n_moves == 9 && !is_win(player);
}

std::vector<bgf::Move<int>> NumericalBoard::get_valid_moves(int symbol) const {
    std::vector<bgf::Move<int>> moves;
    int parity = symbol % 2;

    for (int num = 1; num <= 9; ++num) {
        if (used[num] || num % 2 != parity) continue;
        for (int i = 0; i < rows; ++i) {
            for (int j = 0; j < columns; ++j) {
                if (board[i][j] == BLANK) moves.emplace_back(i, j, num);
            }
        }
    }
    return moves;
}

// ==================== NumericalConsoleUI ====================

NumericalConsoleUI::NumericalConsoleUI()
    : bgf::ConsoleUI<int>(3) {
}

void NumericalConsoleUI::display_board_matrix(const std::vector<std::vector<int>>& matrix) const {
    if (matrix.empty() || matrix[0].empty()) return;

    int rows = static_cast<int>(matrix.size());
    int cols = static_cast<int>(matrix[0].size());

    std::cout << "\n    ";
    for (int j = 0; j < cols; ++j)
        std::cout << std::setw(cell_width + 1) << j;
    std::cout << "\n   " << std::string((cell_width + 2) * cols, '-') << "\n";

    for (int i = 0; i < rows; ++i) {
        std::cout << std::setw(2) << i << " |";
        for (int j = 0; j < cols; ++j) {
            if (matrix[i][j] == 0) std::cout << std::setw(cell_width) << '.' << " |";
            else std::cout << std::setw(cell_width) << matrix[i][j] << " |";
        }
        std::cout << "\n   " << std::string((cell_width + 2) * cols, '-') << "\n";
    }
    std::cout << std::endl;
}

std::array<std::shared_ptr<bgf::Player<int>>, 2> NumericalConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, int symbol) -> std::shared_ptr<bgf::Player<int>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        if (type == bgf::PlayerType::AI) {
            // No smart AI for this game: fall back to a random computer player
            std::cout << "Smart AI is not available in this game. Using Random Computer instead.\n";
            type = bgf::PlayerType::RANDOM;
        }

        if (type == bgf::PlayerType::RANDOM)
            return std::make_shared<bgf::RandomPlayer<int>>(name, symbol);

        return std::make_shared<bgf::Player<int>>(name, symbol, bgf::PlayerType::HUMAN);
    };

    return {
        create_player("Player 1 (odd numbers 1,3,5,7,9)", 1),
        create_player("Player 2 (even numbers 2,4,6,8)", 2)
    };
}

std::optional<bgf::Move<int>> NumericalConsoleUI::get_human_move(const bgf::Player<int>& player) {
    int x, y, num;
    bool odd = (player.get_symbol() % 2 == 1);

    std::cout << "\n" << player.get_name() << " (" << (odd ? "odd" : "even")
        << " numbers), enter x y number: ";

    while (!(std::cin >> x >> y >> num) || x < 0 || x > 2 || y < 0 || y > 2 || num < 1 || num > 9) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter x (0-2), y (0-2), number (1-9): ";
    }

    return bgf::Move<int>(x, y, num);
}
