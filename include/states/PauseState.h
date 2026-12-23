#pragma once

#include "states/GameState.h"

namespace tetris {

class PauseState : public GameState {
private:
    int selectedIndex_ = 0;

public:
    static constexpr int ITEM_COUNT = 3;

    PauseState() = default;

    void handleInput(GameEngine& engine) override;
    void handleMouseClick(GameEngine& engine, float x, float y) override;
    void update(GameEngine& engine, float dt) override;
    void render(GameEngine& engine) override;
    StateId getStateId() const override { return StateId::Paused; }

    int getSelectedIndex() const { return selectedIndex_; }
};

} // namespace tetris
