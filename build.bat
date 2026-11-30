@echo off
setlocal enabledelayedexpansion

echo === Building Treasure Hunt (C++ Engine + Java GUI) ===

where g++ >nul 2>nul
if %errorlevel%==0 (
    echo [C++] Compiling with g++...
    g++ -std=c++17 -O2 -Wall -Wextra -Iinclude src/Board.cpp src/Enemy.cpp src/GameEngine.cpp src/Protocol.cpp src/ConsoleUI.cpp src/main.cpp -o treasure_hunt.exe
    if errorlevel 1 (
        echo [ERROR] C++ build failed.
        exit /b 1
    )
    echo [C++] Compiling unit tests...
    g++ -std=c++17 -O2 -Wall -Wextra -Iinclude src/Board.cpp src/Enemy.cpp src/GameEngine.cpp src/Protocol.cpp src/ConsoleUI.cpp tests/test_engine.cpp -o test_engine.exe
    if errorlevel 1 (
        echo [ERROR] Test build failed.
        exit /b 1
    )
    echo [C++] Running unit tests...
    test_engine.exe
    if errorlevel 1 (
        echo [ERROR] Unit tests failed.
        exit /b 1
    )
) else (
    where cl >nul 2>nul
    if %errorlevel%==0 (
        echo [C++] Compiling with MSVC cl...
        cl /std:c++17 /O2 /EHsc /Iinclude src\Board.cpp src\Enemy.cpp src\GameEngine.cpp src\Protocol.cpp src\ConsoleUI.cpp src\main.cpp /Fe:treasure_hunt.exe
        if errorlevel 1 exit /b 1
        cl /std:c++17 /O2 /EHsc /Iinclude src\Board.cpp src\Enemy.cpp src\GameEngine.cpp src\Protocol.cpp src\ConsoleUI.cpp tests\test_engine.cpp /Fe:test_engine.exe
        if errorlevel 1 exit /b 1
        test_engine.exe
        if errorlevel 1 exit /b 1
    ) else (
        echo [WARNING] No C++ compiler ^(g++ or cl^) found in PATH.
        echo Install MinGW-w64 / MSYS2 or Visual Studio Build Tools to compile C++.
    )
)

where javac >nul 2>nul
if %errorlevel%==0 (
    echo [Java] Compiling Swing GUI...
    if not exist out mkdir out
    javac -d out gui/TreasureHuntGUI.java
    if errorlevel 1 (
        echo [ERROR] Java GUI build failed.
        exit /b 1
    )
    echo [Java] Done! Run GUI with: java -cp out TreasureHuntGUI
) else (
    echo [INFO] javac not found in PATH. Skipping Java Swing GUI build.
    echo        You can still play the C++ console version directly: treasure_hunt.exe
)

echo === Build Complete ===
