#include "GameEngine.hpp"
#include "Protocol.hpp"

#include <cassert>
#include <iostream>
#include <queue>
#include <sstream>
#include <vector>

using namespace th;

namespace {

int countReachableTiles(const Board& board, Position start) {
    int R = board.rows();
    int C = board.cols();
    std::vector<std::vector<bool>> vis(R, std::vector<bool>(C, false));
    std::queue<Position> q;
    q.push(start);
    vis[start.row][start.col] = true;
    int count = 0;
    const int dr[4] = {-1, 1, 0, 0};
    const int dc[4] = {0, 0, -1, 1};
    while (!q.empty()) {
        Position cur = q.front();
        q.pop();
        ++count;
        for (int d = 0; d < 4; ++d) {
            Position nxt{cur.row + dr[d], cur.col + dc[d]};
            if (board.isWalkable(nxt) && !vis[nxt.row][nxt.col]) {
                vis[nxt.row][nxt.col] = true;
                q.push(nxt);
            }
        }
    }
    return count;
}

void testBoardGenerationAndReachability() {
    GameEngine engine;
    for (Difficulty diff : {Difficulty::Easy, Difficulty::Medium, Difficulty::Hard}) {
        engine.newGame(diff, 12345);
        const Board& board = engine.board();
        const BoardConfig& cfg = engine.config();

        int treasures = 0;
        int walkable = 0;
        for (int r = 0; r < board.rows(); ++r) {
            for (int c = 0; c < board.cols(); ++c) {
                TileType t = board.getTile({r, c});
                if (t != TileType::Wall) ++walkable;
                if (t == TileType::Treasure) ++treasures;
            }
        }
        assert(treasures == cfg.treasureCount);
        assert(countReachableTiles(board, engine.playerPos()) == walkable);
        assert(board.getTile(engine.exitPos()) == TileType::Exit);
    }
}

void testMovementAndBounds() {
    GameEngine engine;
    engine.newGame(Difficulty::Easy, 42);
    int initialStamina = engine.stats().stamina;

    // Moving Up from (0, 0) is out of bounds and must not spend stamina
    bool movedUp = engine.movePlayer(Direction::Up);
    assert(!movedUp);
    assert(engine.stats().stamina == initialStamina);
    assert(engine.playerPos() == (Position{0, 0}));

    // Moving Right or Down should work (neighbors of start have no walls)
    bool movedRight = engine.movePlayer(Direction::Right);
    assert(movedRight);
    assert(engine.stats().moves == 1);
}

void testRadarPing() {
    GameEngine engine;
    engine.newGame(Difficulty::Medium, 99);
    int pingsBefore = engine.stats().radarPings;
    bool ok = engine.useRadarPing();
    assert(ok);
    assert(engine.stats().radarPings == pingsBefore - 1);
    assert(engine.lastEvent().find("Radar Ping") != std::string::npos);
}

void testProtocolSession() {
    ProtocolSession session;
    std::istringstream in("NEW EASY 77\nMOVE D\nPING\nQUIT\n");
    std::ostringstream out;
    session.run(in, out);

    std::string output = out.str();
    assert(output.find("BEGIN_STATE") != std::string::npos);
    assert(output.find("END_STATE") != std::string::npos);
    assert(output.find("DIFFICULTY Easy") != std::string::npos);
    assert(output.find("GRID_START") != std::string::npos);
    assert(output.find("BYE") != std::string::npos);
}

} // namespace

int main() {
    testBoardGenerationAndReachability();
    testMovementAndBounds();
    testRadarPing();
    testProtocolSession();
    std::cout << "All Treasure Hunt C++ unit tests passed!\n";
    return 0;
}
