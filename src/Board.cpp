#include "Board.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <queue>

namespace th {

namespace {
constexpr int kDirRow[4] = {-1, 1, 0, 0};
constexpr int kDirCol[4] = {0, 0, -1, 1};
} // namespace

void Board::generate(const BoardConfig& config, Position playerStart, Position exitPos, std::mt19937& rng) {
    rows_ = config.rows;
    cols_ = config.cols;
    grid_.assign(rows_, std::vector<TileType>(cols_, TileType::Empty));
    revealed_.assign(rows_, std::vector<bool>(cols_, false));

    grid_[exitPos.row][exitPos.col] = TileType::Exit;

    // Collect candidate cells for walls (avoiding start, its immediate neighbors, and exit)
    std::vector<Position> wallCandidates;
    for (int r = 0; r < rows_; ++r) {
        for (int c = 0; c < cols_; ++c) {
            Position p{r, c};
            if (p == playerStart || p == exitPos) {
                continue;
            }
            if (std::abs(r - playerStart.row) + std::abs(c - playerStart.col) <= 1) {
                continue;
            }
            wallCandidates.push_back(p);
        }
    }
    std::shuffle(wallCandidates.begin(), wallCandidates.end(), rng);

    int wallsPlaced = 0;
    for (const Position& p : wallCandidates) {
        if (wallsPlaced >= config.wallCount) {
            break;
        }
        grid_[p.row][p.col] = TileType::Wall;
        if (isAllWalkableConnected(playerStart)) {
            ++wallsPlaced;
        } else {
            grid_[p.row][p.col] = TileType::Empty;
        }
    }

    // Gather remaining empty cells for items
    std::vector<Position> itemCells;
    for (int r = 0; r < rows_; ++r) {
        for (int c = 0; c < cols_; ++c) {
            Position p{r, c};
            if (grid_[r][c] == TileType::Empty && p != playerStart) {
                itemCells.push_back(p);
            }
        }
    }
    std::shuffle(itemCells.begin(), itemCells.end(), rng);

    size_t idx = 0;
    auto placeItems = [&](TileType type, int count, bool avoidNearStart) {
        int placed = 0;
        while (placed < count && idx < itemCells.size()) {
            Position p = itemCells[idx++];
            if (avoidNearStart &&
                std::abs(p.row - playerStart.row) + std::abs(p.col - playerStart.col) <= 2) {
                continue;
            }
            grid_[p.row][p.col] = type;
            ++placed;
        }
    };

    placeItems(TileType::Treasure, config.treasureCount, true);
    placeItems(TileType::Relic, config.relicCount, true);
    placeItems(TileType::Trap, config.trapCount, true);
    placeItems(TileType::Potion, config.potionCount, false);
    placeItems(TileType::RadarCharge, config.radarChargeCount, false);
}

bool Board::inBounds(Position pos) const {
    return pos.row >= 0 && pos.row < rows_ && pos.col >= 0 && pos.col < cols_;
}

TileType Board::getTile(Position pos) const {
    if (!inBounds(pos)) {
        return TileType::Wall;
    }
    return grid_[pos.row][pos.col];
}

void Board::setTile(Position pos, TileType type) {
    if (inBounds(pos)) {
        grid_[pos.row][pos.col] = type;
    }
}

bool Board::isRevealed(Position pos) const {
    if (!inBounds(pos)) {
        return false;
    }
    return revealed_[pos.row][pos.col];
}

void Board::setRevealed(Position pos, bool revealed) {
    if (inBounds(pos)) {
        revealed_[pos.row][pos.col] = revealed;
    }
}

void Board::revealAround(Position center, int radius) {
    for (int r = center.row - radius; r <= center.row + radius; ++r) {
        for (int c = center.col - radius; c <= center.col + radius; ++c) {
            Position p{r, c};
            if (inBounds(p)) {
                int dist = std::abs(r - center.row) + std::abs(c - center.col);
                if (dist <= radius + 1 && std::max(std::abs(r - center.row), std::abs(c - center.col)) <= radius) {
                    revealed_[r][c] = true;
                }
            }
        }
    }
}

bool Board::isWalkable(Position pos) const {
    return inBounds(pos) && grid_[pos.row][pos.col] != TileType::Wall;
}

int Board::nearestTileDistance(Position from, TileType target) const {
    bool found = false;
    Position p = nearestTilePosition(from, target, found);
    if (!found) {
        return -1;
    }
    return std::abs(p.row - from.row) + std::abs(p.col - from.col);
}

Position Board::nearestTilePosition(Position from, TileType target, bool& found) const {
    found = false;
    Position best{0, 0};
    int bestDist = std::numeric_limits<int>::max();
    for (int r = 0; r < rows_; ++r) {
        for (int c = 0; c < cols_; ++c) {
            if (grid_[r][c] == target) {
                int d = std::abs(r - from.row) + std::abs(c - from.col);
                if (d < bestDist) {
                    bestDist = d;
                    best = Position{r, c};
                    found = true;
                }
            }
        }
    }
    return best;
}

std::vector<Position> Board::getEmptyPositions() const {
    std::vector<Position> result;
    for (int r = 0; r < rows_; ++r) {
        for (int c = 0; c < cols_; ++c) {
            if (grid_[r][c] == TileType::Empty) {
                result.push_back(Position{r, c});
            }
        }
    }
    return result;
}

bool Board::isAllWalkableConnected(Position start) const {
    if (!isWalkable(start)) {
        return false;
    }
    int totalWalkable = 0;
    for (int r = 0; r < rows_; ++r) {
        for (int c = 0; c < cols_; ++c) {
            if (grid_[r][c] != TileType::Wall) {
                ++totalWalkable;
            }
        }
    }

    std::vector<std::vector<bool>> visited(rows_, std::vector<bool>(cols_, false));
    std::queue<Position> q;
    q.push(start);
    visited[start.row][start.col] = true;
    int reached = 0;

    while (!q.empty()) {
        Position cur = q.front();
        q.pop();
        ++reached;

        for (int d = 0; d < 4; ++d) {
            Position nxt{cur.row + kDirRow[d], cur.col + kDirCol[d]};
            if (isWalkable(nxt) && !visited[nxt.row][nxt.col]) {
                visited[nxt.row][nxt.col] = true;
                q.push(nxt);
            }
        }
    }

    return reached == totalWalkable;
}

} // namespace th
