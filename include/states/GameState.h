#pragma once

#include "core/Types.h"

namespace tetris {

class GameEngine;

// State Interface (Slide 12, 16, 17: State Pattern)
class GameState {
public:
    virtual ~GameState() = default;

    virtual void handleInput(GameEngine& engine) = 0;
    virtual void handleMouseClick(GameEngine& engine, float x, float y) { (void)engine; (void)x; (void)y; }
    virtual void update(GameEngine& engine, float dt) = 0;
    virtual void render(GameEngine& engine) = 0;
    virtual StateId getStateId() const = 0;
};

} // namespace tetris
