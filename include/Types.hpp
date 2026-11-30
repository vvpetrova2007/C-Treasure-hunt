#pragma once

#include <string>

namespace th {

enum class TileType {
    Empty = 0,
    Wall,
    Treasure,
    Relic,       // High-value bonus treasure
    Trap,        // Hidden until stepped on or scanned
    Potion,      // Restores HP and stamina
    RadarCharge, // Adds a radar ping charge
    Exit         // Unlocks when all main treasures are collected
};

enum class Difficulty {
    Easy = 0,
    Medium,
    Hard
};

enum class Direction {
    Up = 0,
    Down,
    Left,
    Right
};

enum class GameStatus {
    Playing = 0,
    Won,
    Lost
};

struct Position {
    int row = 0;
    int col = 0;

    bool operator==(const Position& other) const {
        return row == other.row && col == other.col;
    }

    bool operator!=(const Position& other) const {
        return !(*this == other);
    }
};

struct BoardConfig {
    int rows = 10;
    int cols = 12;
    int wallCount = 20;
    int treasureCount = 4;
    int relicCount = 1;
    int trapCount = 6;
    int potionCount = 2;
    int radarChargeCount = 2;
    int enemyCount = 2;
    int startHp = 3;
    int startStamina = 60;
    int startRadarPings = 3;
    int visionRadius = 2;
};

struct GameStats {
    int hp = 3;
    int maxHp = 3;
    int stamina = 60;
    int maxStamina = 60;
    int score = 0;
    int moves = 0;
    int treasuresCollected = 0;
    int totalTreasures = 0;
    int relicsCollected = 0;
    int radarPings = 3;
    bool exitUnlocked = false;
};

inline BoardConfig getConfigForDifficulty(Difficulty diff) {
    switch (diff) {
        case Difficulty::Easy:
            return BoardConfig{9, 11, 14, 3, 1, 4, 3, 3, 1, 4, 70, 4, 3};
        case Difficulty::Medium:
            return BoardConfig{11, 13, 22, 4, 2, 7, 2, 2, 2, 3, 65, 3, 2};
        case Difficulty::Hard:
            return BoardConfig{13, 15, 32, 6, 2, 11, 2, 2, 3, 3, 60, 2, 2};
    }
    return BoardConfig{};
}

inline std::string difficultyToString(Difficulty diff) {
    switch (diff) {
        case Difficulty::Easy: return "Easy";
        case Difficulty::Medium: return "Medium";
        case Difficulty::Hard: return "Hard";
    }
    return "Medium";
}

} // namespace th
