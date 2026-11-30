#include "ConsoleUI.hpp"

#include <cctype>
#include <iostream>
#include <string>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace th {

void ConsoleUI::enableAnsiColors() const {
#ifdef _WIN32
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut != INVALID_HANDLE_VALUE) {
        DWORD mode = 0;
        if (GetConsoleMode(hOut, &mode)) {
            SetConsoleMode(hOut, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
        }
    }
#endif
}

void ConsoleUI::clearScreen() const {
    std::cout << "\033[2J\033[H";
}

Difficulty ConsoleUI::promptDifficulty() const {
    std::cout << "\nSelect Difficulty:\n"
              << "  [1] Easy   (9x11, 3 Treasures, 1 Guardian)\n"
              << "  [2] Medium (11x13, 4 Treasures, 2 Guardians)\n"
              << "  [3] Hard   (13x15, 6 Treasures, 3 Guardians)\n"
              << "Choice (default 2): ";
    std::string line;
    std::getline(std::cin, line);
    if (!line.empty()) {
        if (line[0] == '1') return Difficulty::Easy;
        if (line[0] == '3') return Difficulty::Hard;
    }
    return Difficulty::Medium;
}

void ConsoleUI::render() const {
    const auto& stats = engine_.stats();
    const auto& board = engine_.board();
    bool revealAll = (engine_.status() != GameStatus::Playing);

    clearScreen();
    std::cout << "\033[1;33m====================================================\033[0m\n";
    std::cout << "\033[1;33m          TREASURE HUNT  (C++17 Engine)             \033[0m\n";
    std::cout << "\033[1;33m====================================================\033[0m\n";

    std::cout << " Difficulty: \033[1;36m" << difficultyToString(engine_.difficulty()) << "\033[0m"
              << "   |  Score: \033[1;33m" << stats.score << "\033[0m"
              << "   |  Moves: " << stats.moves << "\n";

    std::cout << " HP: \033[1;31m" << stats.hp << "/" << stats.maxHp << "\033[0m"
              << "   |  Stamina: \033[1;32m" << stats.stamina << "/" << stats.maxStamina << "\033[0m"
              << "   |  Radar Pings: \033[1;35m" << stats.radarPings << "\033[0m\n";

    std::cout << " Treasures: \033[1;33m" << stats.treasuresCollected << "/" << stats.totalTreasures << "\033[0m"
              << "   |  Relics: " << stats.relicsCollected
              << "   |  Proximity: \033[1;36m" << engine_.getProximityLabel() << "\033[0m\n";

    std::cout << "\n  +";
    for (int c = 0; c < board.cols(); ++c) std::cout << "--";
    std::cout << "-+\n";

    for (int r = 0; r < board.rows(); ++r) {
        std::cout << "  | ";
        for (int c = 0; c < board.cols(); ++c) {
            Position p{r, c};
            if (p == engine_.playerPos()) {
                std::cout << "\033[1;32m@\033[0m ";
            } else if (!revealAll && !board.isRevealed(p) && p != engine_.exitPos()) {
                std::cout << "\033[90m~\033[0m ";
            } else if (engine_.hasEnemyAt(p)) {
                std::cout << "\033[1;31mG\033[0m ";
            } else {
                switch (board.getTile(p)) {
                    case TileType::Wall:
                        std::cout << "\033[37m#\033[0m ";
                        break;
                    case TileType::Treasure:
                        std::cout << "\033[1;33m$\033[0m ";
                        break;
                    case TileType::Relic:
                        std::cout << "\033[1;35m*\033[0m ";
                        break;
                    case TileType::Trap:
                        std::cout << "\033[31m^\033[0m ";
                        break;
                    case TileType::Potion:
                        std::cout << "\033[1;32m+\033[0m ";
                        break;
                    case TileType::RadarCharge:
                        std::cout << "\033[1;36m?\033[0m ";
                        break;
                    case TileType::Exit:
                        if (stats.exitUnlocked) {
                            std::cout << "\033[1;36mO\033[0m ";
                        } else {
                            std::cout << "\033[33mE\033[0m ";
                        }
                        break;
                    case TileType::Empty:
                    default:
                        std::cout << "\033[90m.\033[0m ";
                        break;
                }
            }
        }
        std::cout << "|\n";
    }

    std::cout << "  +";
    for (int c = 0; c < board.cols(); ++c) std::cout << "--";
    std::cout << "-+\n";

    std::cout << "\n Legend: \033[1;32m@\033[0m Player  \033[1;33m$\033[0m Treasure  "
              << "\033[1;35m*\033[0m Relic  \033[31m^\033[0m Trap  "
              << "\033[1;31mG\033[0m Guardian  \033[1;32m+\033[0m Potion  "
              << "\033[1;36m?\033[0m Sonar  \033[1;36mE/O\033[0m Exit\n";

    std::cout << "\n Status: " << engine_.lastEvent() << "\n";

    if (engine_.status() == GameStatus::Won) {
        std::cout << "\n \033[1;32m*** VICTORY! YOU ESCAPED WITH THE TREASURE! ***\033[0m\n";
    } else if (engine_.status() == GameStatus::Lost) {
        std::cout << "\n \033[1;31m*** GAME OVER ***\033[0m\n";
    }

    std::cout << "\n Controls: [W] Up  [S] Down  [A] Left  [D] Right  [R] Radar Ping  [N] New Game  [Q] Quit\n";
    std::cout << " > " << std::flush;
}

void ConsoleUI::run() {
    enableAnsiColors();
    clearScreen();
    std::cout << "Welcome to TREASURE HUNT!\n";
    engine_.newGame(promptDifficulty());

    std::string input;
    while (true) {
        render();
        if (!std::getline(std::cin, input)) {
            break;
        }
        if (input.empty()) {
            continue;
        }
        char cmd = static_cast<char>(std::toupper(static_cast<unsigned char>(input[0])));
        if (cmd == 'Q') {
            std::cout << "Thanks for playing Treasure Hunt!\n";
            break;
        } else if (cmd == 'N') {
            engine_.newGame(promptDifficulty());
        } else if (cmd == 'W') {
            engine_.movePlayer(Direction::Up);
        } else if (cmd == 'S') {
            engine_.movePlayer(Direction::Down);
        } else if (cmd == 'A') {
            engine_.movePlayer(Direction::Left);
        } else if (cmd == 'D') {
            engine_.movePlayer(Direction::Right);
        } else if (cmd == 'R') {
            engine_.useRadarPing();
        }
    }
}

} // namespace th
