#include "factory/TetrominoFactory.h"
#include <algorithm>
#include "entities/ConcretePieces.h"

namespace tetris {

TetrominoFactory::TetrominoFactory()
    : rng_(std::random_device{}()) {
    ensureQueueFilled();
}

TetrominoFactory::TetrominoFactory(uint32_t fixedSeed)
    : rng_(fixedSeed) {
    ensureQueueFilled();
}

void TetrominoFactory::refillBag() {
    bag_ = {
        PieceType::I, PieceType::O, PieceType::T,
        PieceType::S, PieceType::Z, PieceType::J, PieceType::L
    };
    std::shuffle(bag_.begin(), bag_.end(), rng_);
    for (PieceType t : bag_) {
        previewQueue_.push_back(t);
    }
}

void TetrominoFactory::ensureQueueFilled() {
    while (previewQueue_.size() < 7) {
        refillBag();
    }
}

void TetrominoFactory::reset() {
    bag_.clear();
    previewQueue_.clear();
    ensureQueueFilled();
}

void TetrominoFactory::reseed(uint32_t seed) {
    rng_.seed(seed);
    reset();
}

std::unique_ptr<Tetromino> TetrominoFactory::createPiece(PieceType type) {
    switch (type) {
        case PieceType::I: return std::make_unique<IPiece>();
        case PieceType::O: return std::make_unique<OPiece>();
        case PieceType::T: return std::make_unique<TPiece>();
        case PieceType::S: return std::make_unique<SPiece>();
        case PieceType::Z: return std::make_unique<ZPiece>();
        case PieceType::J: return std::make_unique<JPiece>();
        case PieceType::L: return std::make_unique<LPiece>();
        default:           return std::make_unique<TPiece>();
    }
}

std::unique_ptr<Tetromino> TetrominoFactory::createNextPiece() {
    ensureQueueFilled();
    PieceType nextType = previewQueue_.front();
    previewQueue_.pop_front();
    ensureQueueFilled();
    return createPiece(nextType);
}

std::vector<PieceType> TetrominoFactory::peekNext(size_t count) {
    while (previewQueue_.size() < count) {
        refillBag();
    }
    std::vector<PieceType> result;
    result.reserve(count);
    for (size_t i = 0; i < count; ++i) {
        result.push_back(previewQueue_[i]);
    }
    return result;
}

} // namespace tetris
