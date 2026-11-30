#pragma once

#include "Board.hpp"
#include "Types.hpp"
#include <random>

namespace th {

class Enemy {
public:
    explicit Enemy(Position pos = {0, 0}) : pos_(pos) {}

    Position position() const { return pos_; }
    void setPosition(Position pos) { pos_ = pos; }

    void step(const Board& board, Position playerPos, std::mt19937& rng);

private:
    Position pos_;
};

} // namespace th
