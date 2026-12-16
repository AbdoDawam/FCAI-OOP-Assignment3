#include "SUS-Tic-Tac-Toe.h"
#include <algorithm>
#include <iostream>
#include <limits>

// ==================== SusBoard ====================

SusBoard::SusBoard()
    : bgf::Board<char>(3, 3, BLANK) {
}

int SusBoard::count_sus_through(int x, int y) const {
    // horizontal, vertical, diagonal, anti-diagonal
    const int dr[4] = { 0, 1, 1,  1 };
    const int dc[4] = { 1, 0, 1, -1 };
    const char pattern[3] = { S_SYMBOL, U_SYMBOL, S_SYMBOL };

    int count = 0;
    for (int d = 0; d < 4; ++d) {
        // (x, y) can be the 1st, 2nd or 3rd letter of the line
        for (int k = 0; k < 3; ++k) {
            int start_r = x - k * dr[d];
            int start_c = y - k * dc[d];

            bool ok = true;
            for (int i = 0; i < 3 && ok; ++i) {
                int r = start_r + i * dr[d];
                int c = start_c + i * dc[d];
                if (!in_bounds(r, c) || board[r][c] != pattern[i]) ok = false;
            }
            if (ok) ++count;
        }
    }
    return count;
}

bool SusBoard::is_full() const {
    return n_moves == rows * columns;
}

bool SusBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (sym != S_SYMBOL && sym != U_SYMBOL) return false;
    if (!in_bounds(x, y) || board[x][y] != BLANK) return false;

    board[x][y] = sym;
    ++n_moves;

    int gained = count_sus_through(x, y);
    (sym == S_SYMBOL ? score_s : score_u) += gained;
    return true;
}

bool SusBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) return false;

    char sym = board[x][y];
    int lost = count_sus_through(x, y);
    (sym == S_SYMBOL ? score_s : score_u) -= lost;

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

int SusBoard::get_score(char symbol) const {
    return symbol == S_SYMBOL ? score_s : score_u;
}

bool SusBoard::is_win(const bgf::Player<char>& player) const {
    if (!is_full()) return false;
    char s = player.get_symbol();
    char other = (s == S_SYMBOL) ? U_SYMBOL : S_SYMBOL;
    return get_score(s) > get_score(other);
}

bool SusBoard::is_lose(const bgf::Player<char>& player) const {
    if (!is_full()) return false;
    char s = player.get_symbol();
    char other = (s == S_SYMBOL) ? U_SYMBOL : S_SYMBOL;
    return get_score(s) < get_score(other);
}

bool SusBoard::is_draw(const bgf::Player<char>& player) const {
    return is_full() && score_s == score_u;
}

std::unique_ptr<bgf::Board<char>> SusBoard::clone() const {
    return std::make_unique<SusBoard>(*this);
}

std::vector<bgf::Move<char>> SusBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve(rows * columns - n_moves);

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

// ==================== SusMinimaxPlayer ====================

SusMinimaxPlayer::SusMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char SusMinimaxPlayer::opponent_symbol() const {
    return (this->symbol == 'S') ? 'U' : 'S';
}

// Returns (my score - opponent score) once the board is full, assuming best play.
int SusMinimaxPlayer::minimax(SusBoard& sim_board, bool is_maximizing) const {
    if (sim_board.get_n_moves() == sim_board.get_rows() * sim_board.get_columns()) {
        return sim_board.get_score(this->symbol) - sim_board.get_score(opponent_symbol());
    }

    if (is_maximizing) {
        int best_score = std::numeric_limits<int>::min();
        for (const auto& move : sim_board.get_valid_moves(this->symbol)) {
            sim_board.update_board(move);
            best_score = std::max(best_score, minimax(sim_board, false));
            sim_board.undo_move(move);
        }
        return best_score;
    }
    else {
        int best_score = std::numeric_limits<int>::max();
        for (const auto& move : sim_board.get_valid_moves(opponent_symbol())) {
            sim_board.update_board(move);
            best_score = std::min(best_score, minimax(sim_board, true));
            sim_board.undo_move(move);
        }
        return best_score;
    }
}

std::optional<bgf::Move<char>> SusMinimaxPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> cloned = board->clone();
    SusBoard* sim_board = dynamic_cast<SusBoard*>(cloned.get());
    if (!sim_board) return std::nullopt;

    std::vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = std::nullopt;

    for (const auto& move : candidates) {
        sim_board->update_board(move);
        int score = minimax(*sim_board, false);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}

// ==================== SusConsoleUI ====================

SusConsoleUI::SusConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

void SusConsoleUI::display_board_matrix(const std::vector<std::vector<char>>& matrix) const {
    bgf::ConsoleUI<char>::display_board_matrix(matrix);
    if (score_board) {
        std::cout << "Score -> S: " << score_board->get_score('S')
            << " | U: " << score_board->get_score('U') << "\n";
    }
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> SusConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<SusMinimaxPlayer>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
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
