#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <unordered_set>
#include <vector>

class WordXOBoard : public bgf::Board<char>
{
private:
    static constexpr char BLANK = ' ';
    std::unordered_set<std::string> dictionary;

    void load_dictionary(const std::string &filename);
    bool is_valid_word(const std::string &word) const;

public:
    WordXOBoard(const std::string &dict_file = "dic.txt");

    bool update_board(const bgf::Move<char> &move) override;
    bool is_win(const bgf::Player<char> &player) const override;
    bool is_draw(const bgf::Player<char> &player) const override;

    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class WordXOConsoleUI : public bgf::ConsoleUI<char>
{
public:
    WordXOConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char> &player) override;
};