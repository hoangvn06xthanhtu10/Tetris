#pragma once

#include "entities/Tetromino.h"

namespace tetris {

class IPiece : public Tetromino {
public:
    IPiece();
    void rotateCW() override;
    void rotateCCW() override;
    std::unique_ptr<Tetromino> clone() const override;
};

class OPiece : public Tetromino {
public:
    OPiece();
    void rotateCW() override;
    void rotateCCW() override;
    std::unique_ptr<Tetromino> clone() const override;
};

class TPiece : public Tetromino {
public:
    TPiece();
    std::unique_ptr<Tetromino> clone() const override;
};

class SPiece : public Tetromino {
public:
    SPiece();
    std::unique_ptr<Tetromino> clone() const override;
};

class ZPiece : public Tetromino {
public:
    ZPiece();
    std::unique_ptr<Tetromino> clone() const override;
};

class JPiece : public Tetromino {
public:
    JPiece();
    std::unique_ptr<Tetromino> clone() const override;
};

class LPiece : public Tetromino {
public:
    LPiece();
    std::unique_ptr<Tetromino> clone() const override;
};

// UML Slide 12 aliases (IBlock..LBlock) + Slide 18-19 names (IPiece..LPiece)
using IBlock = IPiece;
using OBlock = OPiece;
using TBlock = TPiece;
using SBlock = SPiece;
using ZBlock = ZPiece;
using JBlock = JPiece;
using LBlock = LPiece;

} // namespace tetris
