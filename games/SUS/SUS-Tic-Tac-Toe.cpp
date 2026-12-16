#include "SUS-Tic-Tac-Toe.h"
#include <iostream>
#include <limits>

SusBoard::SusBoard()
    : bgf::Board<char>(3, 3, BLANK) {
}

int SusBoard::count_all_sus() const {
    auto is_sus = [this](int r1, int c1, int r2, int c2, int r3, int c3) {
        return board[r1][c1] == 'S' && board[r2][c2] == 'U' && board[r3][c3] == 'S';
    };

    int count = 0;
    for (int i = 0; i < 3; ++i) {
        count += is_sus(i, 0, i, 1, i, 2);
        count += is_sus(0, i, 1, i, 2, i);
    }
    count += is_sus(0, 0, 1, 1, 2, 2);
    count += is_sus(0, 2, 1, 1, 2, 0);
    return count;
}

bool SusBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if ((sym != 'S' && sym != 'U') || !in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

    int before = count_all_sus();
    board[x][y] = sym;
    ++n_moves;

    int gained = count_all_sus() - before;
    (sym == 'S' ? score_s : score_u) += gained;
    return true;
}

int SusBoard::get_score(char symbol) const {
    return (symbol == 'S') ? score_s : score_u;
}

bool SusBoard::is_win(const bgf::Player<char>& player) const {
    if (n_moves < 9) return false;
    char s = player.get_symbol();
    return get_score(s) > get_score(s == 'S' ? 'U' : 'S');
}

bool SusBoard::is_lose(const bgf::Player<char>& player) const {
    if (n_moves < 9) return false;
    char s = player.get_symbol();
    return get_score(s) < get_score(s == 'S' ? 'U' : 'S');
}

bool SusBoard::is_draw(const bgf::Player<char>&) const {
    return n_moves == 9 && score_s == score_u;
}

std::vector<bgf::Move<char>> SusBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve(9 - n_moves);

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

SusConsoleUI::SusConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> SusConsoleUI::setup_players() {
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
        create_player("Player S", 'S'),
        create_player("Player U", 'U')
    };
}

std::optional<bgf::Move<char>> SusConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter x and y (0 to 2): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 2: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}
