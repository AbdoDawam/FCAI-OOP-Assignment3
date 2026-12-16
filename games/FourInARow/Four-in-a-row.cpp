#include "Four-in-a-row.h"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <limits>

// ==================== FourInARowBoard ====================

FourInARowBoard::FourInARowBoard()
    : bgf::Board<char>(ROWS, COLS, BLANK) {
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

bool FourInARowBoard::undo_move(const bgf::Move<char>& move) {
    int column = move.get_y();
    if (column < 0 || column >= columns) return false;

    // remove the top-most piece of the column
    for (int r = 0; r < rows; ++r) {
        if (board[r][column] != BLANK) {
            board[r][column] = BLANK;
            --n_moves;
            return true;
        }
    }
    return false;
}

bool FourInARowBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();

    // horizontal, vertical, diagonal, anti-diagonal
    const int dr[4] = { 0, 1, 1,  1 };
    const int dc[4] = { 1, 0, 1, -1 };

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            for (int d = 0; d < 4; ++d) {
                bool ok = true;
                for (int k = 0; k < 4 && ok; ++k) {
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

std::unique_ptr<bgf::Board<char>> FourInARowBoard::clone() const {
    return std::make_unique<FourInARowBoard>(*this);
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

// ==================== FourInARowMinimaxPlayer ====================

FourInARowMinimaxPlayer::FourInARowMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI),
    opponent_probe("Opponent", (symbol == 'X') ? 'O' : 'X', bgf::PlayerType::HUMAN) {
}

char FourInARowMinimaxPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

// Static heuristic: reward open windows of 4 cells that only contain my pieces,
// penalise windows that only contain the opponent's, plus a small centre bonus.
int FourInARowMinimaxPlayer::evaluate(const bgf::Board<char>& sim_board) const {
    const int rows = sim_board.get_rows();
    const int cols = sim_board.get_columns();
    const char me = this->symbol;
    const char opp = opponent_symbol();
    const int window_score[5] = { 0, 1, 10, 50, 0 };

    int score = 0;

    int center = cols / 2;
    for (int r = 0; r < rows; ++r) {
        if (sim_board.get_cell(r, center) == me) score += 3;
        else if (sim_board.get_cell(r, center) == opp) score -= 3;
    }

    const int dr[4] = { 0, 1, 1,  1 };
    const int dc[4] = { 1, 0, 1, -1 };

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            for (int d = 0; d < 4; ++d) {
                int end_r = r + 3 * dr[d];
                int end_c = c + 3 * dc[d];
                if (!sim_board.in_bounds(end_r, end_c)) continue;

                int mine = 0, theirs = 0;
                for (int k = 0; k < 4; ++k) {
                    char cell = sim_board.get_cell(r + dr[d] * k, c + dc[d] * k);
                    if (cell == me) ++mine;
                    else if (cell == opp) ++theirs;
                }

                if (theirs == 0) score += window_score[mine];
                else if (mine == 0) score -= window_score[theirs];
            }
        }
    }
    return score;
}

std::vector<bgf::Move<char>> FourInARowMinimaxPlayer::ordered_moves(
    const bgf::Board<char>& sim_board, char symbol) const {
    std::vector<bgf::Move<char>> moves = sim_board.get_valid_moves(symbol);
    int center = sim_board.get_columns() / 2;

    // centre columns first -> better alpha-beta pruning
    std::stable_sort(moves.begin(), moves.end(),
        [center](const bgf::Move<char>& a, const bgf::Move<char>& b) {
            return std::abs(a.get_y() - center) < std::abs(b.get_y() - center);
        });
    return moves;
}

int FourInARowMinimaxPlayer::search(bgf::Board<char>& sim_board, int depth, int ply,
    int alpha, int beta, bool is_maximizing) const {
    const int WIN_SCORE = 1000000;

    if (sim_board.is_win(*this)) return WIN_SCORE - ply;
    if (sim_board.is_win(opponent_probe)) return ply - WIN_SCORE;
    if (sim_board.is_draw(*this)) return 0;
    if (depth == 0) return evaluate(sim_board);

    if (is_maximizing) {
        int best_score = std::numeric_limits<int>::min();
        for (const auto& move : ordered_moves(sim_board, this->symbol)) {
            sim_board.update_board(move);
            best_score = std::max(best_score, search(sim_board, depth - 1, ply + 1, alpha, beta, false));
            sim_board.undo_move(move);

            alpha = std::max(alpha, best_score);
            if (alpha >= beta) break;
        }
        return best_score;
    }
    else {
        int best_score = std::numeric_limits<int>::max();
        for (const auto& move : ordered_moves(sim_board, opponent_symbol())) {
            sim_board.update_board(move);
            best_score = std::min(best_score, search(sim_board, depth - 1, ply + 1, alpha, beta, true));
            sim_board.undo_move(move);

            beta = std::min(beta, best_score);
            if (alpha >= beta) break;
        }
        return best_score;
    }
}

std::optional<bgf::Move<char>> FourInARowMinimaxPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> sim_board = board->clone();
    if (!sim_board) return std::nullopt;

    std::vector<bgf::Move<char>> candidates = ordered_moves(*sim_board, this->symbol);
    if (candidates.empty()) return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = std::nullopt;

    for (const auto& move : candidates) {
        sim_board->update_board(move);
        int score = search(*sim_board, SEARCH_DEPTH - 1, 1,
            std::numeric_limits<int>::min(), std::numeric_limits<int>::max(), false);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}

// ==================== FourInARowConsoleUI ====================

FourInARowConsoleUI::FourInARowConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FourInARowConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<FourInARowMinimaxPlayer>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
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

    // Row is irrelevant: the board drops the piece to the lowest empty cell.
    return bgf::Move<char>(0, column, player.get_symbol());
}
