#pragma once

#include <array>
#include <memory>
#include <vector>
#include "core/Types.h"

namespace tetris {

struct CellCoord {
    int x = 0;
    int y = 0;
};

// Abstract Base Class: Tetromino (demonstrating Abstraction, Encapsulation, Inheritance & Polymorphism)
class Tetromino {
protected:
    int x_ = 3;
    int y_ = 0;
    int rotationState_ = 0; // 0: Spawn, 1: Right (CW), 2: 180, 3: Left (CCW)
    int shape_[MATRIX_SIZE][MATRIX_SIZE]{};
    Color color_{};
    PieceType type_ = PieceType::None;

public:
    Tetromino(PieceType type, Color color);
    virtual ~Tetromino() = default;

    // Movement & Position
    void move(int dx, int dy);
    void setPosition(int x, int y);
    void resetToSpawn();

    // Polymorphic SRS Rotation (3x3 default; overridden by IPiece 4x4 and OPiece invariant)
    virtual void rotateCW();
    virtual void rotateCCW();
    virtual std::unique_ptr<Tetromino> clone() const = 0;

    // Accessors
    int getX() const { return x_; }
    int getY() const { return y_; }
    int getRotationState() const { return rotationState_; }
    PieceType getType() const { return type_; }
    Color getColor() const { return color_; }
    int getCell(int row, int col) const;

    // Returns occupied board coordinates for current (x_, y_) or custom (atX, atY)
    std::vector<CellCoord> getOccupiedCells() const;
    std::vector<CellCoord> getOccupiedCellsAt(int atX, int atY) const;
};

} // namespace tetris
