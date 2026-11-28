#include "states/PauseState.h"
#include <memory>
#include "core/GameEngine.h"
#include "states/MenuState.h"
#include "states/PlayingState.h"

namespace tetris {

void PauseState::handleInput(GameEngine& engine) {
    if (engine.consumeKeyPress(KeyAction::Pause) || engine.consumeKeyPress(KeyAction::Back)) {
        engine.getSoundManager().playSFX(SoundEvent::MenuSelect);
        engine.changeState(std::make_unique<PlayingState>());
        return;
    }
    if (engine.consumeKeyPress(KeyAction::MenuUp)) {
        selectedIndex_ = (selectedIndex_ + ITEM_COUNT - 1) % ITEM_COUNT;
        engine.getSoundManager().playSFX(SoundEvent::MenuSelect);
    }
    if (engine.consumeKeyPress(KeyAction::MenuDown)) {
        selectedIndex_ = (selectedIndex_ + 1) % ITEM_COUNT;
        engine.getSoundManager().playSFX(SoundEvent::MenuSelect);
    }
    if (engine.consumeKeyPress(KeyAction::Mute)) {
        engine.getSoundManager().toggleMuteAll();
    }
    if (engine.consumeKeyPress(KeyAction::Confirm) || engine.consumeKeyPress(KeyAction::HardDrop)) {
        engine.getSoundManager().playSFX(SoundEvent::MenuSelect);
        if (selectedIndex_ == 0) {
            engine.changeState(std::make_unique<PlayingState>());
            return;
        } else if (selectedIndex_ == 1) {
            engine.startNewGame();
            engine.changeState(std::make_unique<PlayingState>());
            return;
        } else if (selectedIndex_ == 2) {
            engine.changeState(std::make_unique<MenuState>());
            return;
        }
    }
}

void PauseState::update(GameEngine& /*engine*/, float /*dt*/) {
    // Gameplay matrix frozen while paused
}

void PauseState::render(GameEngine& engine) {
    engine.getRenderer().renderWindow(engine);
}

} // namespace tetris
