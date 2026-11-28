#include "states/HighScoreState.h"
#include <memory>
#include "core/GameEngine.h"
#include "states/MenuState.h"
#include "states/PlayingState.h"

namespace tetris {

void HighScoreState::handleInput(GameEngine& engine) {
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
