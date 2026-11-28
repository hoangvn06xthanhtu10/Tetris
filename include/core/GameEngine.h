#pragma once

#include <array>
#include <deque>
#include <filesystem>
#include <memory>
#include <string>
#include "board/Board.h"
#include "core/Types.h"
#include "managers/ScoreManager.h"
#include "managers/SoundManager.h"
#include "states/GameState.h"
#include "ui/D2DRenderer.h"

namespace tetris {

// Context Class in State Pattern & Central Coordinator (Slide 12, 16, 17)
class GameEngine {
private:
    ScoreManager scoreMgr_;
    SoundManager soundMgr_;
    Board board_;
    D2DRenderer renderer_;

    std::unique_ptr<GameState> currentState_;
    std::unique_ptr<GameState> retiredState_; // Kept alive until tick completes for safe self-transitions

    std::deque<KeyAction> pressedQueue_;
    std::array<bool, 16> heldActions_{};

    void* hwnd_ = nullptr;
    bool running_ = false;
    float currentFps_ = 60.0f;

public:
    GameEngine();
    ~GameEngine();

    bool initializeWindowMode(void* hInstance, int nCmdShow);
    bool initializeHeadless(bool initRendererForScreenshots = false);
    void run();
    void requestQuit() { running_ = false; }
    bool isRunning() const { return running_; }

    // Core loop methods (UML Slide 12)
    void processInput();
    void update(float dt);
    void render();
    void stepFrame(float dt);

    // State Pattern transitions
    void changeState(std::unique_ptr<GameState> newState);
    StateId getCurrentStateId() const;
    const GameState* getCurrentState() const { return currentState_.get(); }

    // Gameplay session control
    void startNewGame();

    // Input queuing & querying (used by both Win32 WndProc and Automated Tests)
    void pushKeyPress(KeyAction action);
    bool consumeKeyPress(KeyAction action);
    void clearPressedQueue() { pressedQueue_.clear(); }
    void setActionHeld(KeyAction action, bool held);
    bool isActionHeld(KeyAction action) const;

    // Subsystem accessors
    Board& getBoard() { return board_; }
    const Board& getBoard() const { return board_; }
    ScoreManager& getScoreManager() { return scoreMgr_; }
    const ScoreManager& getScoreManager() const { return scoreMgr_; }
    SoundManager& getSoundManager() { return soundMgr_; }
    const SoundManager& getSoundManager() const { return soundMgr_; }
    D2DRenderer& getRenderer() { return renderer_; }

    float getCurrentFps() const { return currentFps_; }
    bool exportScreenshot(const std::filesystem::path& pngPath);
};

} // namespace tetris
