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
    bool mouseClickPending_ = false;
    float mouseClickX_ = 0.0f;
    float mouseClickY_ = 0.0f;

    void* hwnd_ = nullptr;
    bool running_ = false;
    float currentFps_ = 60.0f;

    // Game mode & Blitz countdown session state
    GameMode gameMode_ = GameMode::Classic;
    int selectedBlitzDurationSec_ = DEFAULT_BLITZ_DURATION_SECONDS;
    float blitzRemainingSec_ = 0.0f;
    float blitzMaxDurationSec_ = static_cast<float>(DEFAULT_BLITZ_DURATION_SECONDS);
    float blitzStartCountdownSec_ = 0.0f;
    GameEndReason lastEndReason_ = GameEndReason::None;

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
    void startNewGame(GameMode mode, int blitzDurationSec = DEFAULT_BLITZ_DURATION_SECONDS, bool withCountdown = false);
    void setSelectedMode(GameMode mode) { gameMode_ = mode; }
    void setSelectedBlitzDuration(int seconds);
    GameMode getGameMode() const { return gameMode_; }
    int getSelectedBlitzDuration() const { return selectedBlitzDurationSec_; }
    float getBlitzRemainingSeconds() const { return blitzRemainingSec_; }
    float getBlitzMaxDurationSeconds() const { return blitzMaxDurationSec_; }
    float getBlitzStartCountdownSeconds() const { return blitzStartCountdownSec_; }
    void addBlitzBonusTime(float seconds);
    void updateBlitzStartCountdown(float dt);
    void updateBlitzTimer(float dt);
    void setLastEndReason(GameEndReason reason) { lastEndReason_ = reason; }
    GameEndReason getLastEndReason() const { return lastEndReason_; }

    // Input queuing & querying (used by both Win32 WndProc and Automated Tests)
    void pushKeyPress(KeyAction action);
    void pushMouseClick(float x, float y) { mouseClickX_ = x; mouseClickY_ = y; mouseClickPending_ = true; }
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
