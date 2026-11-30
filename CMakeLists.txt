cmake_minimum_required(VERSION 3.16)
project(TreasureHunt LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(treasure_core STATIC
    src/Board.cpp
    src/Enemy.cpp
    src/GameEngine.cpp
    src/Protocol.cpp
    src/ConsoleUI.cpp
)
target_include_directories(treasure_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

if(MSVC)
    target_compile_options(treasure_core PRIVATE /W4 /permissive-)
else()
    target_compile_options(treasure_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(treasure_hunt src/main.cpp)
target_link_libraries(treasure_hunt PRIVATE treasure_core)

enable_testing()
add_executable(test_engine tests/test_engine.cpp)
target_link_libraries(test_engine PRIVATE treasure_core)
add_test(NAME EngineTests COMMAND test_engine)
