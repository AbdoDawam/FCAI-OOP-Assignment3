#include "WordXO.h"
#include <fstream>
#include <iostream>
#include <limits>
#include <iostream>
using namespace std;

// ==================== WordXOBoard ====================

WordXOBoard::WordXOBoard(const std::string &dict_file)
    : bgf::Board<char>(3, 3, BLANK)
{
    load_dictionary(dict_file);
}

// Load Words File
void WordXOBoard::load_dictionary(const std::string &filename)
{
    std::ifstream file(filename);
    if (!file.is_open())
    {
        std::cout << "Warning: Could not open" << filename << endl;
        return;
    }

    std::string word;
    while (file >> word)
    {
        if (word.size() == 3)
        {
            dictionary.insert(word);
        }
    }
}

bool WordXOBoard::is_valid_word(const std::string &word) const
{
    if (word.find(BLANK) != std::string::npos)
    {
        return false;
    }
    return dictionary.find(word) != dictionary.end();
}

//=====================================//

bool WordXOBoard::update_board(const bgf::Move<char> &move)
{
    int x = move.get_x();
    int y = move.get_y();
    char letter = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK)
    {
        return false;
    }

    board[x][y] = letter;
    ++n_moves;
    return true;
}

//=====================================//

bool WordXOBoard::is_win(const bgf::Player<char> &player) const
{
    for (int i = 0; i < 3; ++i)
    {
        if (is_valid_word({board[i][0], board[i][1], board[i][2]}) ||
            is_valid_word({board[0][i], board[1][i], board[2][i]}) ||
            is_valid_word({board[0][0], board[1][1], board[2][2]}) ||
            is_valid_word({board[0][2], board[1][1], board[2][0]}))
        {
            return true;
        }
    }
    return false;
}

bool WordXOBoard::is_draw(const bgf::Player<char> &player) const
{
    return n_moves == 9 && !is_win(player);
}

std::vector<bgf::Move<char>> WordXOBoard::get_valid_moves(char symbol) const
{
    std::vector<bgf::Move<char>> moves;
    moves.reserve((9 - n_moves) * 26);

    for (int i = 0; i < rows; ++i)
    {
        for (int j = 0; j < columns; ++j)
        {
            if (board[i][j] == BLANK)
            {
                for (char ch = 'A'; ch <= 'Z'; ++ch)
                {
                    moves.emplace_back(i, j, ch);
                }
            }
        }
    }
    return moves;
}

// ==================== WordXOConsoleUI ====================

WordXOConsoleUI::WordXOConsoleUI()
    : bgf::ConsoleUI<char>(3)
{
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> WordXOConsoleUI::setup_players()
{
    auto create_player = [this](const std::string &label, char tag) -> std::shared_ptr<bgf::Player<char>>
    {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type)
        {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, tag);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, tag, bgf::PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player 1", '1'),
        create_player("Player 2", '2')};
}

std::optional<bgf::Move<char>> WordXOConsoleUI::get_human_move(const bgf::Player<char> &player)
{
    int x, y;
    char letter;
    std::cout << "\n"
              << player.get_name() << ", enter x and y (0 to 2)and a letter (A-Z): ";

    while (!(std::cin >> x >> y >> letter) || x < 0 || x > 2 || y < 0 || y > 2)
    {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter x and y (0 to 2) and a letter (A-Z): ";
    }
    return bgf::Move<char>(x, y, letter);
}