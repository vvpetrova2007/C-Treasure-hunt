#include "Enemy.hpp"

#include <algorithm>
#include <cmath>
#include <queue>
#include <vector>

namespace th {

namespace {
constexpr int kDirRow[4] = {-1, 1, 0, 0};
constexpr int kDirCol[4] = {0, 0, -1, 1};
} // namespace

void Enemy::step(const Board& board, Position playerPos, std::mt19937& rng) {
    int distToPlayer = std::abs(pos_.row - playerPos.row) + std::abs(pos_.col - playerPos.col);

    // Chase the player via BFS shortest path if within aggro range
    if (distToPlayer <= 4 && distToPlayer > 0) {
        int R = board.rows();
        int C = board.cols();
        std::vector<std::vector<bool>> visited(R, std::vector<bool>(C, false));
        std::vector<std::vector<Position>> firstStep(R, std::vector<Position>(C, pos_));
        std::queue<Position> q;

        visited[pos_.row][pos_.col] = true;
        for (int d = 0; d < 4; ++d) {
            Position nxt{pos_.row + kDirRow[d], pos_.col + kDirCol[d]};
            if (board.isWalkable(nxt) && board.getTile(nxt) != TileType::Exit) {
                visited[nxt.row][nxt.col] = true;
                firstStep[nxt.row][nxt.col] = nxt;
                q.push(nxt);
            }
        }

        while (!q.empty()) {
            Position cur = q.front();
            q.pop();
            if (cur == playerPos) {
                pos_ = firstStep[cur.row][cur.col];
                return;
            }
            for (int d = 0; d < 4; ++d) {
                Position nxt{cur.row + kDirRow[d], cur.col + kDirCol[d]};
                if (board.isWalkable(nxt) && board.getTile(nxt) != TileType::Exit && !visited[nxt.row][nxt.col]) {
                    visited[nxt.row][nxt.col] = true;
                    firstStep[nxt.row][nxt.col] = firstStep[cur.row][cur.col];
                    q.push(nxt);
                }
            }
        }
    }

    // Otherwise patrol randomly among valid adjacent tiles
    std::vector<Position> choices;
    for (int d = 0; d < 4; ++d) {
        Position nxt{pos_.row + kDirRow[d], pos_.col + kDirCol[d]};
        if (board.isWalkable(nxt) && board.getTile(nxt) != TileType::Exit) {
            choices.push_back(nxt);
        }
    }
    if (!choices.empty()) {
        std::uniform_int_distribution<size_t> dist(0, choices.size() - 1);
        pos_ = choices[dist(rng)];
    }
}

} // namespace th
