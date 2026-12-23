#pragma once

#include "states/GameState.h"

namespace tetris {

class PlayingState : public GameState {
private:
    float leftHoldTimer_ = 0.0f;
    float rightHoldTimer_ = 0.0f;
    float leftRepeatTimer_ = 0.0f;
    float rightRepeatTimer_ = 0.0f;

public:
    PlayingState() = default;

    void handleInput(GameEngine& engine) override;
    void update(GameEngine& engine, float dt) override;
    void render(GameEngine& engine) override;
    StateId getStateId() const override { return StateId::Playing; }
};

} // namespace tetris
