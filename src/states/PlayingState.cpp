#include "states/PlayingState.h"
#include <memory>
#include "core/GameEngine.h"
#include "states/GameOverState.h"
#include "states/PauseState.h"

namespace tetris {

void PlayingState::handleInput(GameEngine& engine) {
    if (engine.consumeKeyPress(KeyAction::Pause) || engine.consumeKeyPress(KeyAction::Back)) {
        engine.getBoard().setSoftDrop(false);
        engine.getSoundManager().playSFX(SoundEvent::MenuSelect);
        engine.changeState(std::make_unique<PauseState>());
        return;
    }
    if (engine.consumeKeyPress(KeyAction::Mute)) {
        engine.getSoundManager().toggleMuteAll();
        engine.getScoreManager().getConfig().sfxEnabled = engine.getSoundManager().isSFXEnabled();
        engine.getScoreManager().getConfig().bgmEnabled = engine.getSoundManager().isBGMEnabled();
        engine.getScoreManager().saveConfig();
    }
    if (engine.consumeKeyPress(KeyAction::Restart)) {
        engine.startNewGame(engine.getGameMode(), engine.getSelectedBlitzDuration(),
                            engine.getGameMode() == GameMode::Blitz);
        return;
    }

    // Freeze piece movement while opening 3-2-1 Blitz countdown is playing
    if (engine.getBlitzStartCountdownSeconds() > 0.0f) {
        return;
    }

    auto& board = engine.getBoard();

    if (engine.consumeKeyPress(KeyAction::MoveLeft)) {
        board.moveHorizontal(-1);
        leftHoldTimer_ = 0.0f;
        leftRepeatTimer_ = 0.0f;
    }
    if (engine.consumeKeyPress(KeyAction::MoveRight)) {
        board.moveHorizontal(1);
        rightHoldTimer_ = 0.0f;
        rightRepeatTimer_ = 0.0f;
    }
    if (engine.consumeKeyPress(KeyAction::RotateCW)) {
        board.rotateCW();
    }
    if (engine.consumeKeyPress(KeyAction::RotateCCW)) {
        board.rotateCCW();
    }
    if (engine.consumeKeyPress(KeyAction::Hold)) {
        board.holdCurrentPiece();
    }
    if (engine.consumeKeyPress(KeyAction::SoftDrop)) {
        board.moveDown(true);
    }
    if (engine.consumeKeyPress(KeyAction::HardDrop)) {
        board.hardDrop();
        if (board.isGameOver()) {
            engine.setLastEndReason(GameEndReason::BlockOut);
            engine.changeState(std::make_unique<GameOverState>());
            return;
        }
    }

    board.setSoftDrop(engine.isActionHeld(KeyAction::SoftDrop));
}

void PlayingState::update(GameEngine& engine, float dt) {
    auto& board = engine.getBoard();
    const auto& cfg = engine.getScoreManager().getConfig();

    // Responsive DAS / ARR auto-shift (< 16ms immediate initial response, NFR-02)
    const bool leftHeld = engine.isActionHeld(KeyAction::MoveLeft);
    const bool rightHeld = engine.isActionHeld(KeyAction::MoveRight);

    if (leftHeld && !rightHeld) {
        leftHoldTimer_ += dt;
        if (leftHoldTimer_ >= cfg.dasSeconds) {
            leftRepeatTimer_ += dt;
            while (leftRepeatTimer_ >= cfg.arrSeconds) {
                leftRepeatTimer_ -= cfg.arrSeconds;
                board.moveHorizontal(-1);
            }
        }
    } else {
        leftHoldTimer_ = 0.0f;
        leftRepeatTimer_ = 0.0f;
    }

    if (rightHeld && !leftHeld) {
        rightHoldTimer_ += dt;
        if (rightHoldTimer_ >= cfg.dasSeconds) {
            rightRepeatTimer_ += dt;
            while (rightRepeatTimer_ >= cfg.arrSeconds) {
                rightRepeatTimer_ -= cfg.arrSeconds;
                board.moveHorizontal(1);
            }
        }
    } else {
        rightHoldTimer_ = 0.0f;
        rightRepeatTimer_ = 0.0f;
    }

    // Opening 3-2-1-GO countdown in interactive Blitz mode
    if (engine.getBlitzStartCountdownSeconds() > 0.0f) {
        engine.updateBlitzStartCountdown(dt);
        engine.getSoundManager().updateBGM();
        return;
    }

    board.update(dt);
    if (engine.getGameMode() == GameMode::Blitz) {
        const float timeBonus = board.consumePendingTimeBonus();
        if (timeBonus > 0.0f) {
            engine.addBlitzBonusTime(timeBonus);
        }
        engine.updateBlitzTimer(dt);
        if (engine.getBlitzRemainingSeconds() <= 0.0f) {
            engine.setLastEndReason(GameEndReason::TimeUp);
            engine.changeState(std::make_unique<GameOverState>());
            return;
        }
    }
    engine.getSoundManager().updateBGM();

    if (board.isGameOver()) {
        engine.setLastEndReason(GameEndReason::BlockOut);
        engine.changeState(std::make_unique<GameOverState>());
    }
}

void PlayingState::render(GameEngine& engine) {
    engine.getRenderer().renderWindow(engine);
}

} // namespace tetris
