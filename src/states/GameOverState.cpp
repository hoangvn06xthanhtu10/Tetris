#include "states/GameOverState.h"
#include <memory>
#include "core/GameEngine.h"
#include "states/HighScoreState.h"
#include "states/MenuState.h"
#include "states/PlayingState.h"

namespace tetris {

void GameOverState::handleInput(GameEngine& engine) {
    if (!scoreSaved_) {
        engine.getScoreManager().saveHighScore("NHOM 81");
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
            engine.changeState(std::make_unique<HighScoreState>());
            return;
        } else {
            engine.changeState(std::make_unique<MenuState>());
            return;
        }
    }
}

void GameOverState::update(GameEngine& engine, float /*dt*/) {
    if (!scoreSaved_) {
        engine.getScoreManager().saveHighScore("NHOM 81");
        scoreSaved_ = true;
    }
}

void GameOverState::render(GameEngine& engine) {
    engine.getRenderer().renderWindow(engine);
}

} // namespace tetris
