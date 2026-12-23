#pragma once

#include <array>
#include <string>
#include "states/GameState.h"

namespace tetris {

class MenuState : public GameState {
private:
    int selectedIndex_ = 0;
    float pulseTimer_ = 0.0f;

public:
    static constexpr int ITEM_COUNT = 4;

    MenuState() = default;

    void handleInput(GameEngine& engine) override;
    void handleMouseClick(GameEngine& engine, float x, float y) override;
    void update(GameEngine& engine, float dt) override;
    void render(GameEngine& engine) override;
    StateId getStateId() const override { return StateId::Menu; }

    int getSelectedIndex() const { return selectedIndex_; }
    float getPulseTimer() const { return pulseTimer_; }
};

} // namespace tetris
