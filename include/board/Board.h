#pragma once

#include <array>
#include <memory>
#include <vector>
#include "core/Types.h"
#include "entities/Tetromino.h"
#include "factory/TetrominoFactory.h"

namespace tetris {

class ScoreManager;
class SoundManager;

// Encapsulated 10x20 Playfield Matrix & Core Gameplay Mechanics (Slide 12, 13, 14)
class Board {
private:
    int grid_[BOARD_ROWS][BOARD_COLS]{};
    std::unique_ptr<Tetromino> currentPiece_;
    std::unique_ptr<Tetromino> holdPiece_;
    TetrominoFactory factory_;

    ScoreManager* scoreMgr_ = nullptr;
    SoundManager* soundMgr_ = nullptr;

    int ghostY_ = 0;
    bool canHoldThisTurn_ = true;
    bool gameOver_ = false;
    bool softDropping_ = false;

    float dropAccumulator_ = 0.0f;
    float lockTimer_ = 0.0f;
    int lockResetCount_ = 0;
    bool isGrounded_ = false;

    // Visual feedback timers
    float tetrisBannerTimer_ = 0.0f;
    float lineClearFlashTimer_ = 0.0f;
    int lastLinesClearedCount_ = 0;

    // Piece spawn statistics (I, O, T, S, Z, J, L) for left-column "THONG KE" panel
    std::array<int, 8> pieceStats_{};

    void spawnNextPiece();
    void onPieceMoved(bool resetLockIfGrounded);
    void recalculateGhostY();
    void lockCurrentPiece();
    bool tryRotate(bool clockwise);

public:
    Board(ScoreManager* scoreMgr = nullptr, SoundManager* soundMgr = nullptr);

    void reset();
    void setManagers(ScoreManager* scoreMgr, SoundManager* soundMgr);
    void reseedFactory(uint32_t seed);

    // Core collision & line mechanics (exact UML signatures + overloads)
    bool checkCollision() const;
    bool checkCollision(const Tetromino& piece, int testX, int testY) const;
    void mergePiece();
    int clearFullLines();

    // Player controls
    bool moveHorizontal(int dx);
    bool moveDown(bool fromSoftDrop = false);
    int hardDrop();
    bool rotateCW();
    bool rotateCCW();
    bool holdCurrentPiece();
    void setSoftDrop(bool active) { softDropping_ = active; }

    // Frame update
    void update(float dt);

    // Read-only state queries (Encapsulation)
    int getCell(int row, int col) const;
    const Tetromino* getCurrentPiece() const { return currentPiece_.get(); }
    const Tetromino* getHoldPiece() const { return holdPiece_.get(); }
    int getGhostY() const { return ghostY_; }
    bool canHold() const { return canHoldThisTurn_; }
    bool isGameOver() const { return gameOver_; }
    bool isGrounded() const { return isGrounded_; }
    float getLockTimer() const { return lockTimer_; }
    float getTetrisBannerTimer() const { return tetrisBannerTimer_; }
    float getLineClearFlashTimer() const { return lineClearFlashTimer_; }
    int getLastLinesClearedCount() const { return lastLinesClearedCount_; }
    int getPieceStat(PieceType type) const;
    std::vector<PieceType> getNextQueue(size_t count = NEXT_QUEUE_SIZE);

    // Controlled test helpers for unit/boundary test fixtures
    void setCellForTest(int row, int col, PieceType type);
    void clearGridForTest();
    void spawnSpecificPieceForTest(PieceType type, int x = 3, int y = 0);
};

} // namespace tetris
