#pragma once

#include "states/GameState.h"

namespace tetris {

class GameOverState : public GameState {
private:
    int selectedIndex_ = 0;
    bool scoreSaved_ = false;

public:
    static constexpr int ITEM_COUNT = 3;

    GameOverState() = default;

    void handleInput(GameEngine& engine) override;
    void handleMouseClick(GameEngine& engine, float x, float y) override;
    void update(GameEngine& engine, float dt) override;
    void render(GameEngine& engine) override;
    StateId getStateId() const override { return StateId::GameOver; }

    int getSelectedIndex() const { return selectedIndex_; }
};

} // namespace tetris
