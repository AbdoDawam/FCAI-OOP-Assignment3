#include "framework/BoardGame_Framework.h"
#include "games/XO/XO_Game.h"
#include "games/Misere/Misere-Tic-Tac-Toe.h"
#include "games/Diamond/Diamond-Tic-Tac-Toe.h"
#include "games/SUS/SUS-Tic-Tac-Toe.h"
#include "games/FourInARow/Four-in-a-row.h"
#include "games/FourByFour/FourByFour_Game.h"
#include "games/FiveByFive/FiveByFiveXO.h"
#include "games/Infinity/InfinityXO.h"
#include "games/Memory/Memory-tic-tac-toe.h"
#include "games/Numerical/Numerical_Game.h"
#include "games/Pyramid/Pyramid_Game.h"
#include "games/WordXO/WordXO.h"
#include <iostream>

void play_xo() {
    auto ui = std::make_shared<XOConsoleUI>();
    auto board = std::make_shared<XOBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_misere() {
    auto ui = std::make_shared<MisereConsoleUI>();
    auto board = std::make_shared<MisereBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_diamond() {
    auto ui = std::make_shared<DiamondConsoleUI>();
    auto board = std::make_shared<DiamondBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_sus() {
    auto ui = std::make_shared<SusConsoleUI>();
    auto board = std::make_shared<SusBoard>();
    ui->attach_board(board.get());
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_four_in_a_row() {
    auto ui = std::make_shared<FourInARowConsoleUI>();
    auto board = std::make_shared<FourInARowBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_four_by_four() {
    auto ui = std::make_shared<FourByFourConsoleUI>();
    auto board = std::make_shared<FourByFourBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_five_by_five() {
    auto ui = std::make_shared<FiveByFiveConsoleUI>();
    auto board = std::make_shared<FiveByFiveBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_infinity() {
    auto ui = std::make_shared<InfinityXOConsoleUI>();
    auto board = std::make_shared<InfinityXOBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_memory() {
    auto ui = std::make_shared<MemoryConsoleUI>();
    auto board = std::make_shared<MemoryBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_numerical() {
    auto ui = std::make_shared<NumericalConsoleUI>();
    auto board = std::make_shared<NumericalBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<int> game(board, players, ui);
    game.run();
}

void play_pyramid() {
    auto ui = std::make_shared<PyramidConsoleUI>();
    auto board = std::make_shared<PyramidBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_word() {
    auto ui = std::make_shared<WordXOConsoleUI>();
    auto board = std::make_shared<WordXOBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

int main() {
    while (true) {
        std::cout << "\n==============================\n"
            << "   XO Board Games Menu\n"
            << "==============================\n"
            << "1. Classic X-O (3x3)\n"
            << "2. Misere Tic-Tac-Toe (3x3)\n"
            << "3. Diamond Tic-Tac-Toe (7x7)\n"
            << "4. SUS (3x3)\n"
            << "5. Four-in-a-row (6x7)\n"
            << "6. 4x4 Tic-Tac-Toe\n"
            << "7. 5x5 Tic-Tac-Toe\n"
            << "8. Infinity Tic-Tac-Toe\n"
            << "9. Memory Tic-Tac-Toe\n"
            << "10. Numerical Tic-Tac-Toe\n"
            << "11. Pyramid Tic-Tac-Toe\n"
            << "12. Word Tic-Tac-Toe\n"
            << "0. Exit\n"
            << "Choose a game: ";

        int choice;
        if (!(std::cin >> choice)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            continue;
        }

        if (choice == 0) break;

        switch (choice) {
        case 1:
            play_xo();
            break;
        case 2:
            play_misere();
            break;
        case 3:
            play_diamond();
            break;
        case 4:
            play_sus();
            break;
        case 5:
            play_four_in_a_row();
            break;
        case 6:
            play_four_by_four();
            break;
        case 7:
            play_five_by_five();
            break;
        case 8:
            play_infinity();
            break;
        case 9:
            play_memory();
            break;
        case 10:
            play_numerical();
            break;
        case 11:
            play_pyramid();
            break;
        case 12:
            play_word();
            break;
        default:
            std::cout << "Invalid choice. Try again.\n";
            break;
        }
    }
    return 0;
}
