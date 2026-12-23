#include "entities/Tetromino.h"

namespace tetris {

Tetromino::Tetromino(PieceType type, Color color)
    : x_(3), y_(0), rotationState_(0), color_(color), type_(type) {
    for (int r = 0; r < MATRIX_SIZE; ++r) {
        for (int c = 0; c < MATRIX_SIZE; ++c) {
            shape_[r][c] = 0;
        }
    }
}

void Tetromino::move(int dx, int dy) {
    x_ += dx;
    y_ += dy;
}

void Tetromino::setPosition(int x, int y) {
    x_ = x;
    y_ = y;
}

void Tetromino::resetToSpawn() {
    while (rotationState_ != 0) {
        rotateCW();
    }
    // Standard Tetris Guideline spawn column: centered in 10-wide playfield (x = 3)
    x_ = 3;
    y_ = (type_ == PieceType::I) ? -1 : 0;
}

// Default SRS 3x3 rotation around center (1, 1) for T, S, Z, J, L
void Tetromino::rotateCW() {
    int temp[MATRIX_SIZE][MATRIX_SIZE]{};
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            temp[c][2 - r] = shape_[r][c];
        }
    }
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            shape_[r][c] = temp[r][c];
        }
    }
    rotationState_ = (rotationState_ + 1) % 4;
}

void Tetromino::rotateCCW() {
    int temp[MATRIX_SIZE][MATRIX_SIZE]{};
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            temp[2 - c][r] = shape_[r][c];
        }
    }
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            shape_[r][c] = temp[r][c];
        }
    }
    rotationState_ = (rotationState_ + 3) % 4;
}

int Tetromino::getCell(int row, int col) const {
    if (row < 0 || row >= MATRIX_SIZE || col < 0 || col >= MATRIX_SIZE) {
        return 0;
    }
    return shape_[row][col];
}

std::vector<CellCoord> Tetromino::getOccupiedCells() const {
    return getOccupiedCellsAt(x_, y_);
}

std::vector<CellCoord> Tetromino::getOccupiedCellsAt(int atX, int atY) const {
    std::vector<CellCoord> cells;
    cells.reserve(4);
    for (int r = 0; r < MATRIX_SIZE; ++r) {
        for (int c = 0; c < MATRIX_SIZE; ++c) {
            if (shape_[r][c] != 0) {
                cells.push_back(CellCoord{atX + c, atY + r});
            }
        }
    }
    return cells;
}

} // namespace tetris
