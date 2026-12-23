#include "states/GameOverState.h"
#include <memory>
#include "core/GameEngine.h"
#include "states/HighScoreState.h"
#include "states/MenuState.h"
#include "states/PlayingState.h"
#include "ui/Theme.h"

namespace tetris {

void GameOverState::handleMouseClick(GameEngine& engine, float x, float y) {
    using namespace theme;
    constexpr float buttonLeft = GAMEOVER_CARD_X + GAMEOVER_BTN_MARGIN_X;
    constexpr float buttonRight = GAMEOVER_CARD_X + GAMEOVER_CARD_W - GAMEOVER_BTN_MARGIN_X;
    if (x < buttonLeft || x > buttonRight) return;

    for (int i = 0; i < ITEM_COUNT; ++i) {
        const float top = GAMEOVER_CARD_Y + GAMEOVER_BTN_FIRST_Y + static_cast<float>(i) * GAMEOVER_BTN_STEP_Y;
        if (y >= top && y <= top + GAMEOVER_BTN_H) {
            selectedIndex_ = i;
            engine.getSoundManager().playSFX(SoundEvent::MenuSelect);
            engine.pushKeyPress(KeyAction::Confirm);
            return;
        }
    }
}

void GameOverState::handleInput(GameEngine& engine) {
    if (!scoreSaved_) {
        engine.getScoreManager().saveHighScore("NHOM 81", engine.getGameMode(),
                                               engine.getGameMode() == GameMode::Blitz ? engine.getSelectedBlitzDuration() : 0);
        scoreSaved_ = true;
    }

    if (engine.consumeKeyPress(KeyAction::MenuUp)) {
        selectedIndex_ = (selectedIndex_ + ITEM_COUNT - 1) % ITEM_COUNT;
        engine.getSoundManager().playSFX(SoundEvent::MenuSelect);
    }
    if (engine.consumeKeyPress(KeyAction::MenuDown)) {
        selectedIndex_ = (selectedIndex_ + 1) % ITEM_COUNT;
        engine.getSoundManager().playSFX(SoundEvent::MenuSelect);
    }
    if (engine.consumeKeyPress(KeyAction::Restart)) {
        engine.startNewGame();
        engine.changeState(std::make_unique<PlayingState>());
        return;
    }
    if (engine.consumeKeyPress(KeyAction::Back)) {
        engine.changeState(std::make_unique<MenuState>());
        return;
    }
    if (engine.consumeKeyPress(KeyAction::Confirm) || engine.consumeKeyPress(KeyAction::HardDrop)) {
        engine.getSoundManager().playSFX(SoundEvent::MenuSelect);
        if (selectedIndex_ == 0) {
            engine.startNewGame();
            engine.changeState(std::make_unique<PlayingState>());
            return;
        } else if (selectedIndex_ == 1) {
            engine.changeState(std::make_unique<HighScoreState>(engine.getGameMode()));
            return;
        } else {
            engine.changeState(std::make_unique<MenuState>());
            return;
        }
    }
}

void GameOverState::update(GameEngine& engine, float /*dt*/) {
    if (!scoreSaved_) {
        engine.getScoreManager().saveHighScore("NHOM 81", engine.getGameMode(),
                                               engine.getGameMode() == GameMode::Blitz ? engine.getSelectedBlitzDuration() : 0);
        scoreSaved_ = true;
    }
}

void GameOverState::render(GameEngine& engine) {
    engine.getRenderer().renderWindow(engine);
}

} // namespace tetris
