#include "states/MenuState.h"
#include <memory>
#include "core/GameEngine.h"
#include "states/HighScoreState.h"
#include "states/ModeSelectState.h"
#include "states/PlayingState.h"
#include "ui/Theme.h"

namespace tetris {

void MenuState::handleMouseClick(GameEngine& engine, float x, float y) {
    using namespace theme;
    constexpr float buttonLeft = MENU_CARD_X + MENU_BTN_MARGIN_X;
    constexpr float buttonRight = MENU_CARD_X + MENU_CARD_W - MENU_BTN_MARGIN_X;
    if (x < buttonLeft || x > buttonRight) return;

    for (int i = 0; i < ITEM_COUNT; ++i) {
        const float top = MENU_CARD_Y + MENU_BTN_FIRST_Y + static_cast<float>(i) * MENU_BTN_STEP_Y;
        if (y >= top && y <= top + MENU_BTN_H) {
            selectedIndex_ = i;
            engine.getSoundManager().playSFX(SoundEvent::MenuSelect);
            engine.pushKeyPress(KeyAction::Confirm);
            return;
        }
    }
}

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
            engine.changeState(std::make_unique<ModeSelectState>(
                engine.getGameMode(), engine.getSelectedBlitzDuration()));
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
