#pragma once

#include "Types.hpp"
#include <random>
#include <vector>

namespace th {

class Board {
public:
    Board() = default;

    void generate(const BoardConfig& config, Position playerStart, Position exitPos, std::mt19937& rng);

    int rows() const { return rows_; }
    int cols() const { return cols_; }

    bool inBounds(Position pos) const;
    TileType getTile(Position pos) const;
    void setTile(Position pos, TileType type);

    bool isRevealed(Position pos) const;
    void setRevealed(Position pos, bool revealed);
    void revealAround(Position center, int radius);

    bool isWalkable(Position pos) const;
    int nearestTileDistance(Position from, TileType target) const;
    Position nearestTilePosition(Position from, TileType target, bool& found) const;
    std::vector<Position> getEmptyPositions() const;

private:
    int rows_ = 0;
    int cols_ = 0;
    std::vector<std::vector<TileType>> grid_;
    std::vector<std::vector<bool>> revealed_;

    bool isAllWalkableConnected(Position start) const;
};

} // namespace th
