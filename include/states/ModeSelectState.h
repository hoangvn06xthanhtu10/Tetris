#pragma once

#include "core/Types.h"
#include "states/GameState.h"

namespace tetris {

class ModeSelectState : public GameState {
private:
    GameMode selectedMode_ = GameMode::Classic;
    int selectedDurationIndex_ = 1; // Defaults to 120s (index 1 of {90, 120, 150, 180})
    int focusedRow_ = 0;            // 0=Classic, 1=Blitz, 2=Duration, 3=Start, 4=Back

public:
    static constexpr int ROW_COUNT = 5;

    ModeSelectState(GameMode initialMode = GameMode::Classic, int initialDurationSec = DEFAULT_BLITZ_DURATION_SECONDS);

    void handleInput(GameEngine& engine) override;
    void handleMouseClick(GameEngine& engine, float x, float y) override;
    void update(GameEngine& engine, float dt) override;
    void render(GameEngine& engine) override;
    StateId getStateId() const override { return StateId::ModeSelect; }

    GameMode getSelectedMode() const { return selectedMode_; }
    int getSelectedDurationIndex() const { return selectedDurationIndex_; }
    int getSelectedDurationSeconds() const { return BLITZ_DURATION_OPTIONS[static_cast<size_t>(selectedDurationIndex_)]; }
    int getFocusedRow() const { return focusedRow_; }
};

} // namespace tetris
