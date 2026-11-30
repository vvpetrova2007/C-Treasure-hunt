#pragma once

#include "GameEngine.hpp"
#include <istream>
#include <ostream>
#include <string>

namespace th {

class ProtocolSession {
public:
    void run(std::istream& in, std::ostream& out);
    bool processLine(const std::string& line, std::ostream& out);
    void writeState(std::ostream& out) const;

    const GameEngine& engine() const { return engine_; }

private:
    GameEngine engine_;
};

} // namespace th
