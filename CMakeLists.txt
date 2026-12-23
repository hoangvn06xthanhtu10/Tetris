cmake_minimum_required(VERSION 3.20)
project(TetrisOOP VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/utf-8 /W4 /EHsc /MP)
    add_compile_definitions(UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN _CRT_SECURE_NO_WARNINGS)
endif()

set(TETRIS_CORE_SOURCES
    src/entities/Tetromino.cpp
    src/entities/ConcretePieces.cpp
    src/factory/TetrominoFactory.cpp
    src/board/Board.cpp
    src/managers/DataPaths.cpp
    src/managers/ScoreManager.cpp
    src/managers/SoundManager.cpp
    src/states/MenuState.cpp
    src/states/ModeSelectState.cpp
    src/states/PlayingState.cpp
    src/states/PauseState.cpp
    src/states/HighScoreState.cpp
    src/states/GameOverState.cpp
    src/ui/D2DRenderer.cpp
    src/core/GameEngine.cpp
)

add_library(TetrisCore STATIC ${TETRIS_CORE_SOURCES})
target_include_directories(TetrisCore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(TetrisCore PUBLIC
    d2d1
    dwrite
    windowscodecs
    winmm
    ole32
    user32
    gdi32
    shell32
)

# Standalone Windows GUI Game Executable (with embedded HUST Icon resource)
add_executable(TetrisOOP WIN32 src/main.cpp src/TetrisOOP.rc)
target_link_libraries(TetrisOOP PRIVATE TetrisCore)
if(MINGW)
    target_link_options(TetrisOOP PRIVATE -municode -static -static-libgcc -static-libstdc++)
endif()

# Automated 25-TC Unit, Integration & Visual Test Suite Executable
add_executable(TetrisTests
    tests/TestMain.cpp
    tests/TestMovementAndDrop.cpp
    tests/TestSRSRotationAndKick.cpp
    tests/TestBoardAndLineClear.cpp
    tests/TestHoldNextGhost.cpp
    tests/TestScoreAndStorage.cpp
    tests/TestStateAndLifecycle.cpp
)
target_include_directories(TetrisTests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/tests)
target_link_libraries(TetrisTests PRIVATE TetrisCore)
