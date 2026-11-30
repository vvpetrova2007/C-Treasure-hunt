#include "Protocol.hpp"

#include <algorithm>
#include <cctype>
#include <sstream>

namespace th {

namespace {
std::string toUpper(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) {
        return static_cast<char>(std::toupper(c));
    });
    return s;
}
} // namespace

void ProtocolSession::run(std::istream& in, std::ostream& out) {
    writeState(out);
    std::string line;
    while (std::getline(in, line)) {
        if (!processLine(line, out)) {
            break;
        }
    }
}

bool ProtocolSession::processLine(const std::string& line, std::ostream& out) {
    std::istringstream iss(line);
    std::string cmd;
    if (!(iss >> cmd)) {
        return true;
    }
    cmd = toUpper(cmd);

    if (cmd == "QUIT" || cmd == "EXIT") {
        out << "BYE\n" << std::flush;
        return false;
    } else if (cmd == "NEW") {
        std::string diffStr;
        unsigned int seed = 0;
        iss >> diffStr;
        if (!(iss >> seed)) {
            seed = 0;
        }
        diffStr = toUpper(diffStr);
        Difficulty diff = Difficulty::Medium;
        if (diffStr == "EASY") diff = Difficulty::Easy;
        else if (diffStr == "HARD") diff = Difficulty::Hard;
        engine_.newGame(diff, seed);
    } else if (cmd == "MOVE") {
        std::string dirStr;
        iss >> dirStr;
        dirStr = toUpper(dirStr);
        if (dirStr == "W" || dirStr == "UP") engine_.movePlayer(Direction::Up);
        else if (dirStr == "S" || dirStr == "DOWN") engine_.movePlayer(Direction::Down);
        else if (dirStr == "A" || dirStr == "LEFT") engine_.movePlayer(Direction::Left);
        else if (dirStr == "D" || dirStr == "RIGHT") engine_.movePlayer(Direction::Right);
    } else if (cmd == "PING") {
        engine_.useRadarPing();
    } else if (cmd == "STATE") {
        // Just emit current state
    }

    writeState(out);
    return true;
}

void ProtocolSession::writeState(std::ostream& out) const {
    const auto& stats = engine_.stats();
    const auto& board = engine_.board();
    bool revealAll = (engine_.status() != GameStatus::Playing);

    std::string statusStr = "PLAYING";
    if (engine_.status() == GameStatus::Won) statusStr = "WON";
    else if (engine_.status() == GameStatus::Lost) statusStr = "LOST";

    out << "BEGIN_STATE\n";
    out << "STATUS " << statusStr << "\n";
    out << "DIFFICULTY " << difficultyToString(engine_.difficulty()) << "\n";
    out << "SIZE " << board.rows() << " " << board.cols() << "\n";
    out << "HP " << stats.hp << " " << stats.maxHp << "\n";
    out << "STAMINA " << stats.stamina << " " << stats.maxStamina << "\n";
    out << "SCORE " << stats.score << "\n";
    out << "MOVES " << stats.moves << "\n";
    out << "TREASURES " << stats.treasuresCollected << " " << stats.totalTreasures << "\n";
    out << "RELICS " << stats.relicsCollected << "\n";
    out << "RADAR " << stats.radarPings << "\n";
    out << "EXIT_OPEN " << (stats.exitUnlocked ? 1 : 0) << "\n";
    out << "PROXIMITY " << engine_.getProximityLabel() << "\n";
    out << "DIST " << engine_.nearestTargetDistance() << "\n";
    out << "EVENT " << engine_.lastEvent() << "\n";
    out << "GRID_START\n";

    for (int r = 0; r < board.rows(); ++r) {
        for (int c = 0; c < board.cols(); ++c) {
            Position p{r, c};
            char ch = '.';
            if (p == engine_.playerPos()) {
                ch = '@';
            } else if (!revealAll && !board.isRevealed(p) && p != engine_.exitPos()) {
                ch = '~';
            } else if (engine_.hasEnemyAt(p)) {
                ch = 'G';
            } else {
                switch (board.getTile(p)) {
                    case TileType::Wall:        ch = '#'; break;
                    case TileType::Treasure:    ch = '$'; break;
                    case TileType::Relic:       ch = '*'; break;
                    case TileType::Trap:        ch = '^'; break;
                    case TileType::Potion:      ch = '+'; break;
                    case TileType::RadarCharge: ch = '?'; break;
                    case TileType::Exit:        ch = stats.exitUnlocked ? 'O' : 'E'; break;
                    case TileType::Empty:
                    default:                    ch = '.'; break;
                }
            }
            out << ch;
        }
        out << "\n";
    }

    out << "GRID_END\n";
    out << "END_STATE\n" << std::flush;
}

} // namespace th
