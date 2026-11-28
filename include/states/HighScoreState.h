#pragma once

#include "states/GameState.h"

namespace tetris {

class HighScoreState : public GameState {
public:
    HighScoreState() = default;

    void handleInput(GameEngine& engine) override;
    void update(GameEngine& engine, float dt) override;
    void render(GameEngine& engine) override;
    StateId getStateId() const override { return StateId::HighScores; }
};

} // namespace tetris
