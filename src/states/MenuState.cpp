#include "states/MenuState.h"
#include <memory>
#include "core/GameEngine.h"
#include "states/HighScoreState.h"
#include "states/PlayingState.h"

namespace tetris {

void MenuState::handleInput(GameEngine& engine) {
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
        engine.getScoreManager().getConfig().sfxEnabled = engine.getSoundManager().isSFXEnabled();
        engine.getScoreManager().getConfig().bgmEnabled = engine.getSoundManager().isBGMEnabled();
        engine.getScoreManager().saveConfig();
    }
    if (engine.consumeKeyPress(KeyAction::ViewHighScores)) {
        engine.getSoundManager().playSFX(SoundEvent::MenuSelect);
        engine.changeState(std::make_unique<HighScoreState>());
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
        } else if (selectedIndex_ == 2) {
            engine.getSoundManager().toggleMuteAll();
            engine.getScoreManager().getConfig().sfxEnabled = engine.getSoundManager().isSFXEnabled();
            engine.getScoreManager().getConfig().bgmEnabled = engine.getSoundManager().isBGMEnabled();
            engine.getScoreManager().saveConfig();
        } else if (selectedIndex_ == 3) {
            engine.requestQuit();
            return;
        }
    }
    if (engine.consumeKeyPress(KeyAction::Back)) {
        engine.requestQuit();
    }
}

void MenuState::update(GameEngine& engine, float dt) {
    pulseTimer_ += dt;
    engine.getSoundManager().updateBGM();
}

void MenuState::render(GameEngine& engine) {
    engine.getRenderer().renderWindow(engine);
}

} // namespace tetris
