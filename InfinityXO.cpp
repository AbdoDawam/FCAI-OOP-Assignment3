#include "InfinityXO.h"
#include <limits>
#include <iostream>
using namespace std;

// ==================== InfinityXOBoard ====================

InfinityXOBoard::InfinityXOBoard()
    : bgf::Board<char>(3, 3, BLANK)
{
}

bool InfinityXOBoard::update_board(const bgf::Move<char> &move)
{
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK)
    {
        return false;
    }

    if (move_history.size() == 6)
    {
        auto [old_x, old_y] = move_history.front();
        move_history.pop();
        board[old_x][old_y] = BLANK;
    }

    board[x][y] = sym;
    move_history.push({x, y});
    ++n_moves;
    return true;
}

bool InfinityXOBoard::is_win(const bgf::Player<char> &player) const
{
    char s = player.get_symbol();

    for (int i = 0; i < 3; ++i)
    {
        if ((board[i][0] == s && board[i][1] == s && board[i][2] == s) ||
            (board[0][i] == s && board[1][i] == s && board[2][i] == s) ||
            (board[0][0] == s && board[1][1] == s && board[2][2] == s) ||
            (board[0][2] == s && board[1][1] == s && board[2][0] == s))
        {
            return true;
        }
    }
    return false;
}

bool InfinityXOBoard::is_draw(const bgf::Player<char> &player) const
{
    return false;
}

vector<bgf::Move<char>> InfinityXOBoard::get_valid_moves(char symbol) const
{
    vector<bgf::Move<char>> moves;

    for (int i = 0; i < rows; ++i)
    {
        for (int j = 0; j < columns; ++j)
        {
            if (board[i][j] == BLANK)
            {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

// ==================== XOConsoleUI ====================

InfinityXOConsoleUI::InfinityXOConsoleUI()
    : bgf::ConsoleUI<char>(3)
{
}

array<shared_ptr<bgf::Player<char>>, 2> InfinityXOConsoleUI::setup_players()
{
    auto create_player = [this](const string &label, char symbol) -> shared_ptr<bgf::Player<char>>
    {
        string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type)
        {
        case bgf::PlayerType::RANDOM:
            return make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')};
}

optional<bgf::Move<char>> InfinityXOConsoleUI::get_human_move(const bgf::Player<char> &player)
{
    int x, y;
    cout << "\n"
         << player.get_name() << " (" << player.get_symbol()
         << "), enter x and y (0 to 2): ";

    while (!(cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2)
    {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid input. Please enter two numbers between 0 and 2: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}