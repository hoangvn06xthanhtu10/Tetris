#include "states/ModeSelectState.h"
#include <memory>
#include "core/GameEngine.h"
#include "states/MenuState.h"
#include "states/PlayingState.h"
#include "ui/Theme.h"

namespace tetris {

ModeSelectState::ModeSelectState(GameMode initialMode, int initialDurationSec)
    : selectedMode_(initialMode),
      focusedRow_(initialMode == GameMode::Blitz ? 1 : 0) {
    for (size_t i = 0; i < BLITZ_DURATION_OPTIONS.size(); ++i) {
        if (BLITZ_DURATION_OPTIONS[i] == initialDurationSec) {
            selectedDurationIndex_ = static_cast<int>(i);
            break;
        }
    }
}

void ModeSelectState::handleMouseClick(GameEngine& engine, float x, float y) {
    using namespace theme;
    constexpr float left = MODESELECT_CARD_X + MODESELECT_MARGIN_X;
    constexpr float right = MODESELECT_CARD_X + MODESELECT_CARD_W - MODESELECT_MARGIN_X;
    constexpr float contentW = right - left;

    if (x < left || x > right) return;

    // 1. Classic mode card
    const float classicTop = MODESELECT_CARD_Y + MODESELECT_CLASSIC_Y;
    if (y >= classicTop && y <= classicTop + MODESELECT_CLASSIC_H) {
        selectedMode_ = GameMode::Classic;
        focusedRow_ = 0;
        engine.setSelectedMode(GameMode::Classic);
        engine.getSoundManager().playSFX(SoundEvent::MenuSelect);
        return;
    }

    // 2. Blitz mode card
    const float blitzTop = MODESELECT_CARD_Y + MODESELECT_BLITZ_Y;
    if (y >= blitzTop && y <= blitzTop + MODESELECT_BLITZ_H) {
        selectedMode_ = GameMode::Blitz;
        focusedRow_ = 1;
        engine.setSelectedMode(GameMode::Blitz);
        engine.setSelectedBlitzDuration(getSelectedDurationSeconds());
        engine.getSoundManager().playSFX(SoundEvent::MenuSelect);
        return;
    }

    // 3. Duration pills (90s / 120s / 150s / 180s)
    const float durTop = MODESELECT_CARD_Y + MODESELECT_DUR_Y;
    if (y >= durTop && y <= durTop + MODESELECT_DUR_H) {
        const float pillW = (contentW - 3.0f * MODESELECT_DUR_GAP) / 4.0f;
        for (int i = 0; i < 4; ++i) {
            const float px = left + static_cast<float>(i) * (pillW + MODESELECT_DUR_GAP);
            if (x >= px && x <= px + pillW) {
                selectedDurationIndex_ = i;
                selectedMode_ = GameMode::Blitz;
                focusedRow_ = 2;
                engine.setSelectedMode(GameMode::Blitz);
                engine.setSelectedBlitzDuration(getSelectedDurationSeconds());
                engine.getSoundManager().playSFX(SoundEvent::MenuSelect);
                return;
            }
        }
    }

    // 4. Start button
    const float startTop = MODESELECT_CARD_Y + MODESELECT_START_Y;
    if (y >= startTop && y <= startTop + MODESELECT_START_H) {
        focusedRow_ = 3;
        engine.getSoundManager().playSFX(SoundEvent::MenuSelect);
        engine.startNewGame(selectedMode_, getSelectedDurationSeconds(),
                            selectedMode_ == GameMode::Blitz);
        engine.changeState(std::make_unique<PlayingState>());
        return;
    }

    // 5. Back button
    const float backTop = MODESELECT_CARD_Y + MODESELECT_BACK_Y;
    if (y >= backTop && y <= backTop + MODESELECT_BACK_H) {
        focusedRow_ = 4;
        engine.getSoundManager().playSFX(SoundEvent::MenuSelect);
        engine.changeState(std::make_unique<MenuState>());
        return;
    }
}

void ModeSelectState::handleInput(GameEngine& engine) {
    if (engine.consumeKeyPress(KeyAction::Back)) {
        engine.getSoundManager().playSFX(SoundEvent::MenuSelect);
        engine.changeState(std::make_unique<MenuState>());
        return;
    }

    if (engine.consumeKeyPress(KeyAction::MenuUp)) {
        focusedRow_ = (focusedRow_ + ROW_COUNT - 1) % ROW_COUNT;
        if (focusedRow_ == 0) selectedMode_ = GameMode::Classic;
        if (focusedRow_ == 1 || focusedRow_ == 2) selectedMode_ = GameMode::Blitz;
        engine.getSoundManager().playSFX(SoundEvent::MenuSelect);
    }
    if (engine.consumeKeyPress(KeyAction::MenuDown)) {
        focusedRow_ = (focusedRow_ + 1) % ROW_COUNT;
        if (focusedRow_ == 0) selectedMode_ = GameMode::Classic;
        if (focusedRow_ == 1 || focusedRow_ == 2) selectedMode_ = GameMode::Blitz;
        engine.getSoundManager().playSFX(SoundEvent::MenuSelect);
    }

    if (engine.consumeKeyPress(KeyAction::MoveLeft)) {
        selectedDurationIndex_ = (selectedDurationIndex_ + 3) % 4;
        selectedMode_ = GameMode::Blitz;
        focusedRow_ = 2;
        engine.setSelectedMode(GameMode::Blitz);
        engine.setSelectedBlitzDuration(getSelectedDurationSeconds());
        engine.getSoundManager().playSFX(SoundEvent::MenuSelect);
    }
    if (engine.consumeKeyPress(KeyAction::MoveRight)) {
        selectedDurationIndex_ = (selectedDurationIndex_ + 1) % 4;
        selectedMode_ = GameMode::Blitz;
        focusedRow_ = 2;
        engine.setSelectedMode(GameMode::Blitz);
        engine.setSelectedBlitzDuration(getSelectedDurationSeconds());
        engine.getSoundManager().playSFX(SoundEvent::MenuSelect);
    }

    if (engine.consumeKeyPress(KeyAction::Mute)) {
        engine.getSoundManager().toggleMuteAll();
        engine.getScoreManager().getConfig().sfxEnabled = engine.getSoundManager().isSFXEnabled();
        engine.getScoreManager().getConfig().bgmEnabled = engine.getSoundManager().isBGMEnabled();
        engine.getScoreManager().saveConfig();
    }

    if (engine.consumeKeyPress(KeyAction::Confirm) || engine.consumeKeyPress(KeyAction::HardDrop)) {
        engine.getSoundManager().playSFX(SoundEvent::MenuSelect);
        if (focusedRow_ == 4) {
            engine.changeState(std::make_unique<MenuState>());
            return;
        }
        if (focusedRow_ == 0) {
            selectedMode_ = GameMode::Classic;
        } else if (focusedRow_ == 1 || focusedRow_ == 2) {
            selectedMode_ = GameMode::Blitz;
        }
        engine.startNewGame(selectedMode_, getSelectedDurationSeconds(),
                            selectedMode_ == GameMode::Blitz);
        engine.changeState(std::make_unique<PlayingState>());
        return;
    }
}

void ModeSelectState::update(GameEngine& engine, float /*dt*/) {
    engine.getSoundManager().updateBGM();
}

void ModeSelectState::render(GameEngine& engine) {
    engine.getRenderer().renderWindow(engine);
}

} // namespace tetris
