#pragma once

#include "GameEngine.hpp"

namespace th {

class ConsoleUI {
public:
    void run();

private:
    GameEngine engine_;

    void enableAnsiColors() const;
    void clearScreen() const;
    void render() const;
    Difficulty promptDifficulty() const;
};

} // namespace th
