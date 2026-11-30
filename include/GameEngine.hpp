#pragma once

#include "Board.hpp"
#include "Enemy.hpp"
#include "Types.hpp"
#include <random>
#include <string>
#include <vector>

namespace th {

class GameEngine {
public:
    GameEngine();

    void newGame(Difficulty difficulty, unsigned int seed = 0);

    bool movePlayer(Direction dir);
    bool useRadarPing();

    Difficulty difficulty() const { return difficulty_; }
    const BoardConfig& config() const { return config_; }
    const Board& board() const { return board_; }
    Position playerPos() const { return playerPos_; }
    Position exitPos() const { return exitPos_; }
    const std::vector<Enemy>& enemies() const { return enemies_; }
    const GameStats& stats() const { return stats_; }
    GameStatus status() const { return status_; }
    const std::string& lastEvent() const { return lastEvent_; }

    bool hasEnemyAt(Position pos) const;
    int nearestTargetDistance() const;
    std::string getProximityLabel() const;

private:
    Difficulty difficulty_ = Difficulty::Medium;
    BoardConfig config_;
    Board board_;
    Position playerPos_{0, 0};
    Position exitPos_{0, 0};
    std::vector<Enemy> enemies_;
    GameStats stats_;
    GameStatus status_ = GameStatus::Playing;
    std::string lastEvent_;
    std::mt19937 rng_;

    void spawnEnemies();
    void resolvePlayerTile();
    void handleEnemyCollision(size_t enemyIndex);
    void relocateEnemy(size_t enemyIndex);
};

} // namespace th
