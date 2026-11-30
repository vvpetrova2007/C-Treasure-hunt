#include "ConsoleUI.hpp"
#include "Protocol.hpp"

#include <iostream>
#include <string>

int main(int argc, char* argv[]) {
    bool protocolMode = false;
    for (int i = 1; i < argc; ++i) {
        if (std::string(argv[i]) == "--protocol") {
            protocolMode = true;
        }
    }

    if (protocolMode) {
        th::ProtocolSession session;
        session.run(std::cin, std::cout);
    } else {
        th::ConsoleUI ui;
        ui.run();
    }
    return 0;
}
