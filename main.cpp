#include "BoardGame_Framework.h"
#include "Memory-tic-tac-toe.h"
#include "Numerical_Game.h"
#include <iostream>
#include <limits>
using namespace std;

void play_numerical() {
    auto ui = make_shared<NumericalConsoleUI>();
    auto board = make_shared<NumericalBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<int> game(board, players, ui);
    game.run();
}

void play_memory_ttt() {
    auto ui = make_shared<XOConsoleUI>();
    auto board = make_shared<XOBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

int main() {
    int choice = -1;

    do {
        cout << "\n+----------------------------------+\n"
             << "|      XO Games Collection      |\n"
             << "+----------------------------------+\n"
             << "  [1] Numerical Tic-Tac-Toe (3x3)\n"
             << "  [2] Memory Tic-Tac-Toe (3x3)\n"
             << "  [0] Quit\n"
             << "------------------------------------\n"
             << "Select an option: ";

        if (!(cin >> choice)) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Invalid input. Please enter a number.\n";
            choice = -1;
            continue;
        }

        if (choice == 1) {
            play_numerical();
        }
        else if (choice == 2) {
            play_memory_ttt();
        }
        else if (choice == 0) {
            cout << "Goodbye!\n";
        }
        else {
            cout << "Invalid choice. Try again.\n";
        }
    } while (choice != 0);

    return 0;
}
