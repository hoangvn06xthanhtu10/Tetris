#include "entities/ConcretePieces.h"

namespace tetris {

// ==================== IPiece (Cyan #00E5FF, 4x4 SRS Rotation) ====================
IPiece::IPiece() : Tetromino(PieceType::I, getGuidelineColor(PieceType::I)) {
    // SRS Spawn State 0: horizontal bar on row 1
    shape_[1][0] = 1;
    shape_[1][1] = 1;
    shape_[1][2] = 1;
    shape_[1][3] = 1;
    x_ = 3;
    y_ = -1; // Places occupied row 1 right at visible top row 0
}

void IPiece::rotateCW() {
    int temp[MATRIX_SIZE][MATRIX_SIZE]{};
    for (int r = 0; r < MATRIX_SIZE; ++r) {
        for (int c = 0; c < MATRIX_SIZE; ++c) {
            temp[c][3 - r] = shape_[r][c];
        }
    }
    for (int r = 0; r < MATRIX_SIZE; ++r) {
        for (int c = 0; c < MATRIX_SIZE; ++c) {
            shape_[r][c] = temp[r][c];
        }
    }
    rotationState_ = (rotationState_ + 1) % 4;
}

void IPiece::rotateCCW() {
    int temp[MATRIX_SIZE][MATRIX_SIZE]{};
    for (int r = 0; r < MATRIX_SIZE; ++r) {
        for (int c = 0; c < MATRIX_SIZE; ++c) {
            temp[3 - c][r] = shape_[r][c];
        }
    }
    for (int r = 0; r < MATRIX_SIZE; ++r) {
        for (int c = 0; c < MATRIX_SIZE; ++c) {
            shape_[r][c] = temp[r][c];
        }
    }
    rotationState_ = (rotationState_ + 3) % 4;
}

std::unique_ptr<Tetromino> IPiece::clone() const {
    return std::make_unique<IPiece>(*this);
}

// ==================== OPiece (Yellow #FFD600, 2x2 Invariant) ====================
OPiece::OPiece() : Tetromino(PieceType::O, getGuidelineColor(PieceType::O)) {
    shape_[0][1] = 1;
    shape_[0][2] = 1;
    shape_[1][1] = 1;
    shape_[1][2] = 1;
}

void OPiece::rotateCW() {
    rotationState_ = (rotationState_ + 1) % 4;
}

void OPiece::rotateCCW() {
    rotationState_ = (rotationState_ + 3) % 4;
}

std::unique_ptr<Tetromino> OPiece::clone() const {
    return std::make_unique<OPiece>(*this);
}

// ==================== TPiece (Purple #AA00FF, 3x3 SRS) ====================
TPiece::TPiece() : Tetromino(PieceType::T, getGuidelineColor(PieceType::T)) {
    shape_[0][1] = 1;
    shape_[1][0] = 1;
    shape_[1][1] = 1;
    shape_[1][2] = 1;
}

std::unique_ptr<Tetromino> TPiece::clone() const {
    return std::make_unique<TPiece>(*this);
}

// ==================== SPiece (Green #00E676, 3x3 SRS) ====================
SPiece::SPiece() : Tetromino(PieceType::S, getGuidelineColor(PieceType::S)) {
    shape_[0][1] = 1;
    shape_[0][2] = 1;
    shape_[1][0] = 1;
    shape_[1][1] = 1;
}

std::unique_ptr<Tetromino> SPiece::clone() const {
    return std::make_unique<SPiece>(*this);
}

// ==================== ZPiece (Red #FF1744, 3x3 SRS) ====================
ZPiece::ZPiece() : Tetromino(PieceType::Z, getGuidelineColor(PieceType::Z)) {
    shape_[0][0] = 1;
    shape_[0][1] = 1;
    shape_[1][1] = 1;
    shape_[1][2] = 1;
}

std::unique_ptr<Tetromino> ZPiece::clone() const {
    return std::make_unique<ZPiece>(*this);
}

// ==================== JPiece (Blue #2979FF, 3x3 SRS) ====================
JPiece::JPiece() : Tetromino(PieceType::J, getGuidelineColor(PieceType::J)) {
    shape_[0][0] = 1;
    shape_[1][0] = 1;
    shape_[1][1] = 1;
    shape_[1][2] = 1;
}

std::unique_ptr<Tetromino> JPiece::clone() const {
    return std::make_unique<JPiece>(*this);
}

// ==================== LPiece (Orange #FF9100, 3x3 SRS) ====================
LPiece::LPiece() : Tetromino(PieceType::L, getGuidelineColor(PieceType::L)) {
    shape_[0][2] = 1;
    shape_[1][0] = 1;
    shape_[1][1] = 1;
    shape_[1][2] = 1;
}

std::unique_ptr<Tetromino> LPiece::clone() const {
    return std::make_unique<LPiece>(*this);
}

} // namespace tetris
