# Treasure Hunt (C++17 Engine + Java Swing GUI)

A grid-based **Treasure Hunt** adventure game powered by a modular **C++17** game engine, playable either directly in the terminal with ANSI colors or through an interactive **Java Swing** 2D graphical window.

---

## Features

- **C++17 Core Engine (`include/`, `src/`)**
  - Procedural maze & ruin generation with **BFS connectivity verification** so every treasure, relic, and exit is guaranteed reachable.
  - **Fog of War** exploration with line-of-sight reveal radius.
  - **Sonar / Radar Ping** (`R`) that expands visibility and calculates exact distance & compass direction to the nearest treasure (`BURNING HOT`, `WARM`, `COOL`, `COLD`).
  - **Temple Guardians (Enemies)** with shortest-path BFS chase AI when you enter aggro range.
  - Pickups & hazards: Golden Treasures (`$`), Ancient Relics (`*`), Healing/Energy Elixirs (`+`), Sonar Batteries (`?`), Hidden Spike Traps (`^`), and the sealed **Exit Portal** (`E` -> `O`).
  - Three difficulty presets: **Easy**, **Medium**, and **Hard**.
- **Java Swing 2D Graphical Frontend (`gui/TreasureHuntGUI.java`)**
  - Connects to the compiled C++ binary (`treasure_hunt --protocol`) over `stdin`/`stdout`.
  - Renders custom 2D tiles, live HUD (HP, Stamina, Score, Treasures, Radar Signal), keyboard (`WASD` / Arrow keys + `R`), mouse click-to-step, and an adventure log.
- **Zero External Dependencies**
  - Uses only standard C++17 and the standard JDK (`javax.swing` / `java.awt`).
  - Includes unit tests (`tests/test_engine.cpp`) and a GitHub Actions CI workflow (`.github/workflows/build.yml`).

---

## Project Structure

```text
treasure-hunt/
├── .github/workflows/build.yml   # Automated CI build & test on GitHub
├── gui/
│   └── TreasureHuntGUI.java      # Java Swing 2D graphical interface
├── include/
│   ├── Board.hpp                 # Grid, fog-of-war, BFS reachability
│   ├── ConsoleUI.hpp             # Colored terminal renderer
│   ├── Enemy.hpp                 # Guardian AI
│   ├── GameEngine.hpp            # Core game loop & rules
│   ├── Protocol.hpp              # Text IPC protocol for the Java GUI
│   └── Types.hpp                 # Shared enums, structs, difficulty configs
├── src/
│   ├── Board.cpp
│   ├── ConsoleUI.cpp
│   ├── Enemy.cpp
│   ├── GameEngine.cpp
│   ├── Protocol.cpp
│   └── main.cpp
├── tests/
│   └── test_engine.cpp           # C++ unit tests
├── build.bat                     # Windows one-click build script
├── CMakeLists.txt                # CMake build configuration
└── .gitignore
```

---

## How to Build & Run

### Option 1: Windows (`build.bat`)
Open Command Prompt or PowerShell inside `treasure-hunt/` and run:
```bat
build.bat
```
- **Play in C++ Terminal Mode:**
  ```bat
  treasure_hunt.exe
  ```
- **Play with Java Swing 2D Graphics:** (requires JDK installed and `treasure_hunt.exe` built)
  ```bat
  java -cp out TreasureHuntGUI
  ```

### Option 2: Manual Commands (`g++` + `javac`)
```bash
# Build C++ engine
g++ -std=c++17 -O2 -Iinclude src/Board.cpp src/Enemy.cpp src/GameEngine.cpp src/Protocol.cpp src/ConsoleUI.cpp src/main.cpp -o treasure_hunt

# Run C++ unit tests
g++ -std=c++17 -O2 -Iinclude src/Board.cpp src/Enemy.cpp src/GameEngine.cpp src/Protocol.cpp src/ConsoleUI.cpp tests/test_engine.cpp -o test_engine
./test_engine

# Build & run Java Swing GUI
mkdir -p out
javac -d out gui/TreasureHuntGUI.java
java -cp out TreasureHuntGUI
```

### Option 3: CMake
```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

---

## Controls

| Key / Input | Action |
|---|---|
| `W` / `Up` | Move North |
| `S` / `Down` | Move South |
| `A` / `Left` | Move West |
| `D` / `Right` | Move East |
| `R` | Trigger Radar Ping |
| Click adjacent tile (GUI) | Move 1 step toward clicked tile |
| `N` (Console) / `New Game` (GUI) | Start a new expedition |
| `Q` (Console) | Quit |
