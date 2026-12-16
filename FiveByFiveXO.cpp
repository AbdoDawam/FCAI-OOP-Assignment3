#include "FiveByFiveXO.h"
#include <iostream>
#include <limits>
#include <iostream>
using namespace std;

// ==================== FiveByFiveBoard ==================== //

FiveByFiveBoard::FiveByFiveBoard()
    : bgf::Board<char>(5, 5, BLANK)
{
}

bool FiveByFiveBoard::update_board(const bgf::Move<char> &move)
{
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK || n_moves >= 24)
    {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;
    return true;
}

int FiveByFiveBoard::count_sequences(char sym) const
{
    int count = 0;

    // Horizontal 3-in-a-row
    for (int r = 0; r < 5; ++r)
    {
        for (int c = 0; c < 3; ++c)
        {
            if (board[r][c] == sym && board[r][c + 1] == sym && board[r][c + 2] == sym)
            {
                ++count;
            }
        }
    }

    // Vertical 3-in-a-row
    for (int c = 0; c < 5; ++c)
    {
        for (int r = 0; r < 3; ++r)
        {
            if (board[r][c] == sym && board[r + 1][c] == sym && board[r + 2][c] == sym)
            {
                ++count;
            }
        }
    }

    // Main diagonal (\) 3-in-a-row
    for (int r = 0; r < 3; ++r)
    {
        for (int c = 0; c < 3; ++c)
        {
            if (board[r][c] == sym && board[r + 1][c + 1] == sym && board[r + 2][c + 2] == sym)
            {
                ++count;
            }
        }
    }

    // Anti-diagonal (/) 3-in-a-row
    for (int r = 0; r < 3; ++r)
    {
        for (int c = 0; c < 3; ++c)
        {
            if (board[r][4 - c] == sym && board[r + 1][3 - c] == sym && board[r + 2][2 - c] == sym)
            {
                ++count;
            }
        }
    }

    return count;
}

//=====================================//

bool FiveByFiveBoard::is_win(const bgf::Player<char> &player) const
{
    if (n_moves < 24)
    {
        return false;
    }
    char me = player.get_symbol();
    char opp = (me == 'X') ? 'O' : 'X';
    return count_sequences(me) > count_sequences(opp);
}

bool FiveByFiveBoard::is_lose(const bgf::Player<char> &player) const
{
    if (n_moves < 24)
    {
        return false;
    }
    char me = player.get_symbol();
    char opp = (me == 'X') ? 'O' : 'X';
    return count_sequences(me) < count_sequences(opp);
}

bool FiveByFiveBoard::is_draw(const bgf::Player<char> &player) const
{
    if (n_moves < 24)
    {
        return false;
    }
    char me = player.get_symbol();
    char opp = (me == 'X') ? 'O' : 'X';
    return count_sequences(me) == count_sequences(opp);
}

// For RandomPlayer
vector<bgf::Move<char>> FiveByFiveBoard::get_valid_moves(char symbol) const
{
    vector<bgf::Move<char>> moves;
    if (n_moves >= 24)
    {
        return moves;
    }

    moves.reserve(25 - n_moves);
    for (int i = 0; i < rows; ++i)
    {
        for (int j = 0; j < columns; ++j)
        {
            if (board[i][j] == BLANK)
            {
                moves.push_back(bgf::Move<char>(i, j, symbol));
            }
        }
    }
    return moves;
}

// ==================== FiveByFiveConsoleUI ==================== //

FiveByFiveConsoleUI::FiveByFiveConsoleUI()
    : bgf::ConsoleUI<char>(3)
{
}

array<shared_ptr<bgf::Player<char>>, 2> FiveByFiveConsoleUI::setup_players()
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

optional<bgf::Move<char>> FiveByFiveConsoleUI::get_human_move(const bgf::Player<char> &player)
{
    int x, y;
    cout << "\n"
         << player.get_name() << " (" << player.get_symbol()
         << "), enter x and y (0 to 4): ";

    while (!(cin >> x >> y) || x < 0 || x > 4 || y < 0 || y > 4)
    {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid input. Please enter two numbers between 0 and 4: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}