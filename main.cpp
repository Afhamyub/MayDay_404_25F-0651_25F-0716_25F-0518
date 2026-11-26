// ============================================================================
// main.cpp
// MayDay-404 - A Real-Time ATC Simulator
// CL2001 Data Structures Lab, Fall 2026 semester project.
//
// Entry point: shows the main menu (Module 10 UI) and starts one game engine
// per New Game, so every game begins with a freshly loaded airspace.
// ============================================================================
#include "GameEngine.h"
#include "LeaderBoard.h"
#include <iostream>
#include <string>
#include <cstdlib>
#include <ctime>

using namespace std;

// Main menu, loaded from mainmenu.txt with a cout fallback.
void mainMenu(const LeaderBoard& board)
{
    if (!board.displayTextFile("mainmenu.txt"))
    {
        cout << "======= MayDay-404 ======" << endl;
        cout << "======= MAIN MENU =======" << endl;
        cout << "[1] New Game" << endl;
        cout << "[2] View Leader Board" << endl;
        cout << "[3] About" << endl;
        cout << "[4] Rules" << endl;
        cout << "[5] Exit" << endl;
        cout << "=========================" << endl;
    }
}

int main()
{
    // Seed the random generator once: it drives the random mapping between
    // scenario events, attackers, jets, corridors and pilots.
    srand((unsigned int)time(0));

    LeaderBoard board("leaderboard.txt");
    bool running = true;

    while (running)
    {
        cout << endl;
        mainMenu(board);

        cout << "Choice: ";
        string line = "";
        getline(cin, line);
        if (cin.eof())
        {
            break;
        }
        int choice = LeaderBoard::toInt(LeaderBoard::trim(line), -1);

        switch (choice)
        {
        case 1:
        {
            // A new engine per game: all structures start empty and the text
            // files are read again.
            GameEngine engine;
            engine.newGame();
            break;
        }
        case 2:
            board.displayLeaderboard();
            break;
        case 3:
            board.displayTextFile("about.txt");
            break;
        case 4:
            board.displayTextFile("rules.txt");
            break;
        case 5:
            running = false;
            cout << "Thank you for playing MayDay-404!" << endl;
            break;
        default:
            cout << "Error: Invalid main menu choice, enter 1 to 5."
                 << endl;
            break;
        }
    }
    return 0;
}
