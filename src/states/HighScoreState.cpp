#include "states/HighScoreState.h"
#include <memory>
#include "core/GameEngine.h"
#include "states/MenuState.h"
#include "states/ModeSelectState.h"
#include "states/PlayingState.h"
#include "ui/Theme.h"

namespace tetris {

void HighScoreState::handleMouseClick(GameEngine& engine, float x, float y) {
    using namespace theme;
    const float tabTop = HIGHSCORE_CARD_Y + HIGHSCORE_TAB_Y;
    if (y >= tabTop && y <= tabTop + HIGHSCORE_TAB_H) {
        if (x >= HIGHSCORE_TAB0_X && x <= HIGHSCORE_TAB0_X + HIGHSCORE_TAB_W) {
            activeTab_ = GameMode::Classic;
            engine.getSoundManager().playSFX(SoundEvent::MenuSelect);
            return;
        }
        if (x >= HIGHSCORE_TAB1_X && x <= HIGHSCORE_TAB1_X + HIGHSCORE_TAB_W) {
            activeTab_ = GameMode::Blitz;
            engine.getSoundManager().playSFX(SoundEvent::MenuSelect);
            return;
        }
    }
    engine.getSoundManager().playSFX(SoundEvent::MenuSelect);
    engine.changeState(std::make_unique<MenuState>());
}

void HighScoreState::handleInput(GameEngine& engine) {
    if (engine.consumeKeyPress(KeyAction::MoveLeft)) {
        activeTab_ = GameMode::Classic;
        engine.getSoundManager().playSFX(SoundEvent::MenuSelect);
    }
    if (engine.consumeKeyPress(KeyAction::MoveRight)) {
        activeTab_ = GameMode::Blitz;
        engine.getSoundManager().playSFX(SoundEvent::MenuSelect);
    }
    if (engine.consumeKeyPress(KeyAction::Back) || engine.consumeKeyPress(KeyAction::Confirm) ||
        engine.consumeKeyPress(KeyAction::Pause)) {
        engine.getSoundManager().playSFX(SoundEvent::MenuSelect);
        engine.changeState(std::make_unique<MenuState>());
        return;
    }
    if (engine.consumeKeyPress(KeyAction::HardDrop)) {
        engine.startNewGame();
        engine.changeState(std::make_unique<PlayingState>());
        return;
    }
}

void HighScoreState::update(GameEngine& /*engine*/, float /*dt*/) {}

void HighScoreState::render(GameEngine& engine) {
    engine.getRenderer().renderWindow(engine);
}

} // namespace tetris
