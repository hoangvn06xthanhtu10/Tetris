#pragma once

#include <deque>
#include <memory>
#include <random>
#include <vector>
#include "core/Types.h"
#include "entities/Tetromino.h"

namespace tetris {

// Factory Method + 7-Bag Randomizer (Slide 12, 18, 19)
class TetrominoFactory {
private:
    std::vector<PieceType> bag_;
    std::deque<PieceType> previewQueue_;
    std::mt19937 rng_;

    void ensureQueueFilled();

public:
    TetrominoFactory();
    explicit TetrominoFactory(uint32_t fixedSeed);

    void refillBag();
    void reset();
    void reseed(uint32_t seed);

    static std::unique_ptr<Tetromino> createPiece(PieceType type);
    std::unique_ptr<Tetromino> createNextPiece();
    std::vector<PieceType> peekNext(size_t count = NEXT_QUEUE_SIZE);
};

} // namespace tetris
