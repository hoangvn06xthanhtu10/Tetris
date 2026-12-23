#pragma once

#include "states/GameState.h"

namespace tetris {

class HighScoreState : public GameState {
private:
    GameMode activeTab_ = GameMode::Classic;

public:
    explicit HighScoreState(GameMode initialTab = GameMode::Classic) : activeTab_(initialTab) {}

    void handleInput(GameEngine& engine) override;
    void handleMouseClick(GameEngine& engine, float x, float y) override;
    void update(GameEngine& engine, float dt) override;
    void render(GameEngine& engine) override;
    StateId getStateId() const override { return StateId::HighScores; }

    GameMode getActiveTab() const { return activeTab_; }
};

} // namespace tetris
