#include "GameEngine.hpp"

#include <algorithm>
#include <cmath>
#include <sstream>

namespace th {

GameEngine::GameEngine() {
    newGame(Difficulty::Medium);
}

void GameEngine::newGame(Difficulty difficulty, unsigned int seed) {
    difficulty_ = difficulty;
    config_ = getConfigForDifficulty(difficulty);
    if (seed == 0) {
        std::random_device rd;
        rng_.seed(rd());
    } else {
        rng_.seed(seed);
    }

    playerPos_ = Position{0, 0};
    exitPos_ = Position{config_.rows - 1, config_.cols - 1};
    board_.generate(config_, playerPos_, exitPos_, rng_);
    board_.revealAround(playerPos_, config_.visionRadius);
    board_.setRevealed(exitPos_, true);

    stats_ = GameStats{};
    stats_.hp = config_.startHp;
    stats_.maxHp = config_.startHp;
    stats_.stamina = config_.startStamina;
    stats_.maxStamina = config_.startStamina;
    stats_.totalTreasures = config_.treasureCount;
    stats_.radarPings = config_.startRadarPings;
    stats_.exitUnlocked = (config_.treasureCount == 0);

    status_ = GameStatus::Playing;
    spawnEnemies();

    std::ostringstream oss;
    oss << "New " << difficultyToString(difficulty) << " expedition started! Find "
        << stats_.totalTreasures << " treasures and reach the Exit.";
    lastEvent_ = oss.str();
}

void GameEngine::spawnEnemies() {
    enemies_.clear();
    std::vector<Position> candidates = board_.getEmptyPositions();
    std::shuffle(candidates.begin(), candidates.end(), rng_);

    for (const Position& p : candidates) {
        if (static_cast<int>(enemies_.size()) >= config_.enemyCount) {
            break;
        }
        int distFromPlayer = std::abs(p.row - playerPos_.row) + std::abs(p.col - playerPos_.col);
        if (distFromPlayer >= 4) {
            enemies_.emplace_back(p);
        }
    }
}

bool GameEngine::movePlayer(Direction dir) {
    if (status_ != GameStatus::Playing) {
        lastEvent_ = "Game is over. Start a new game to play again.";
        return false;
    }

    Position next = playerPos_;
    switch (dir) {
        case Direction::Up:    --next.row; break;
        case Direction::Down:  ++next.row; break;
        case Direction::Left:  --next.col; break;
        case Direction::Right: ++next.col; break;
    }

    if (!board_.inBounds(next)) {
        lastEvent_ = "You reached the edge of the ancient ruins.";
        return false;
    }
    if (board_.getTile(next) == TileType::Wall) {
        lastEvent_ = "Blocked by a solid stone wall.";
        return false;
    }

    playerPos_ = next;
    ++stats_.moves;
    --stats_.stamina;
    board_.revealAround(playerPos_, config_.visionRadius);
    lastEvent_.clear();

    resolvePlayerTile();

    // Check if player walked into an enemy
    for (size_t i = 0; i < enemies_.size(); ++i) {
        if (enemies_[i].position() == playerPos_) {
            handleEnemyCollision(i);
            break;
        }
    }

    // Move enemies if game continues
    if (status_ == GameStatus::Playing) {
        for (size_t i = 0; i < enemies_.size(); ++i) {
            enemies_[i].step(board_, playerPos_, rng_);
            if (enemies_[i].position() == playerPos_) {
                handleEnemyCollision(i);
                if (status_ != GameStatus::Playing) {
                    break;
                }
            }
        }
    }

    if (status_ == GameStatus::Playing) {
        if (stats_.hp <= 0) {
            status_ = GameStatus::Lost;
            lastEvent_ += " You fell in battle! Game Over.";
        } else if (stats_.stamina <= 0) {
            status_ = GameStatus::Lost;
            lastEvent_ += " You collapsed from exhaustion! Game Over.";
        }
    }

    if (lastEvent_.empty()) {
        lastEvent_ = "Moved cautiously. Radar reads: " + getProximityLabel() + ".";
    }
    return true;
}

void GameEngine::resolvePlayerTile() {
    TileType tile = board_.getTile(playerPos_);
    switch (tile) {
        case TileType::Treasure: {
            board_.setTile(playerPos_, TileType::Empty);
            ++stats_.treasuresCollected;
            stats_.score += 100;
            lastEvent_ = "Found a Golden Treasure! (+100 pts)";
            if (stats_.treasuresCollected >= stats_.totalTreasures && !stats_.exitUnlocked) {
                stats_.exitUnlocked = true;
                lastEvent_ += " All treasures collected — Exit Portal UNLOCKED!";
            }
            break;
        }
        case TileType::Relic: {
            board_.setTile(playerPos_, TileType::Empty);
            ++stats_.relicsCollected;
            stats_.score += 250;
            lastEvent_ = "Discovered an Ancient Relic! (+250 pts)";
            break;
        }
        case TileType::Potion: {
            board_.setTile(playerPos_, TileType::Empty);
            int prevHp = stats_.hp;
            stats_.hp = std::min(stats_.maxHp, stats_.hp + 1);
            stats_.stamina = std::min(stats_.maxStamina, stats_.stamina + 15);
            stats_.score += 25;
            if (stats_.hp > prevHp) {
                lastEvent_ = "Drank a Healing Elixir! (+1 HP, +15 Stamina)";
            } else {
                lastEvent_ = "Drank an Energy Elixir! (+15 Stamina)";
            }
            break;
        }
        case TileType::RadarCharge: {
            board_.setTile(playerPos_, TileType::Empty);
            stats_.radarPings += 2;
            stats_.score += 25;
            lastEvent_ = "Picked up a Sonar Battery! (+2 Radar Pings)";
            break;
        }
        case TileType::Trap: {
            board_.setTile(playerPos_, TileType::Empty);
            --stats_.hp;
            lastEvent_ = "Triggered a hidden spike trap! (-1 HP)";
            break;
        }
        case TileType::Exit: {
            if (stats_.exitUnlocked) {
                int bonus = stats_.stamina * 5 + stats_.hp * 50;
                stats_.score += bonus;
                status_ = GameStatus::Won;
                std::ostringstream oss;
                oss << "Escaped with all treasures! Victory bonus +" << bonus
                    << " pts. Final Score: " << stats_.score;
                lastEvent_ = oss.str();
            } else {
                int remaining = stats_.totalTreasures - stats_.treasuresCollected;
                std::ostringstream oss;
                oss << "Exit Portal is sealed! Collect " << remaining
                    << " more treasure(s) first.";
                lastEvent_ = oss.str();
            }
            break;
        }
        default:
            break;
    }
}

void GameEngine::handleEnemyCollision(size_t enemyIndex) {
    --stats_.hp;
    if (!lastEvent_.empty()) {
        lastEvent_ += " ";
    }
    lastEvent_ += "Ambushed by a Temple Guardian! (-1 HP)";
    relocateEnemy(enemyIndex);
}

void GameEngine::relocateEnemy(size_t enemyIndex) {
    std::vector<Position> candidates = board_.getEmptyPositions();
    std::shuffle(candidates.begin(), candidates.end(), rng_);
    for (const Position& p : candidates) {
        int dist = std::abs(p.row - playerPos_.row) + std::abs(p.col - playerPos_.col);
        if (dist >= 4 && !hasEnemyAt(p)) {
            enemies_[enemyIndex].setPosition(p);
            return;
        }
    }
}

bool GameEngine::useRadarPing() {
    if (status_ != GameStatus::Playing) {
        lastEvent_ = "Game is over. Start a new game first.";
        return false;
    }
    if (stats_.radarPings <= 0) {
        lastEvent_ = "No Radar Pings remaining! Look for Sonar Batteries (?).";
        return false;
    }

    --stats_.radarPings;
    board_.revealAround(playerPos_, config_.visionRadius + 2);

    bool found = false;
    Position targetPos = exitPos_;
    std::string targetName = "Exit Portal";

    if (!stats_.exitUnlocked) {
        targetPos = board_.nearestTilePosition(playerPos_, TileType::Treasure, found);
        targetName = "nearest Treasure";
    } else {
        found = true;
    }

    if (!found) {
        lastEvent_ = "Radar Ping: No treasures detected.";
        return true;
    }

    int dr = targetPos.row - playerPos_.row;
    int dc = targetPos.col - playerPos_.col;
    int dist = std::abs(dr) + std::abs(dc);

    std::string dirText;
    if (dr < 0) dirText += "North";
    else if (dr > 0) dirText += "South";
    if (dc < 0) dirText += (dirText.empty() ? "West" : "-West");
    else if (dc > 0) dirText += (dirText.empty() ? "East" : "-East");
    if (dirText.empty()) dirText = "Here";

    std::ostringstream oss;
    oss << "Radar Ping [" << getProximityLabel() << "]: " << targetName
        << " is " << dist << " step(s) " << dirText << ".";
    lastEvent_ = oss.str();
    return true;
}

bool GameEngine::hasEnemyAt(Position pos) const {
    for (const Enemy& e : enemies_) {
        if (e.position() == pos) {
            return true;
        }
    }
    return false;
}

int GameEngine::nearestTargetDistance() const {
    if (stats_.exitUnlocked) {
        return std::abs(exitPos_.row - playerPos_.row) + std::abs(exitPos_.col - playerPos_.col);
    }
    return board_.nearestTileDistance(playerPos_, TileType::Treasure);
}

std::string GameEngine::getProximityLabel() const {
    int d = nearestTargetDistance();
    if (d < 0) {
        return "EXIT OPEN";
    }
    if (d <= 2) return "BURNING HOT";
    if (d <= 5) return "WARM";
    if (d <= 9) return "COOL";
    return "COLD";
}

} // namespace th
