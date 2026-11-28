#include "board/Board.h"
#include <algorithm>
#include "entities/SRSData.h"
#include "managers/ScoreManager.h"
#include "managers/SoundManager.h"

namespace tetris {

Board::Board(ScoreManager* scoreMgr, SoundManager* soundMgr)
    : scoreMgr_(scoreMgr), soundMgr_(soundMgr) {
    reset();
}

void Board::setManagers(ScoreManager* scoreMgr, SoundManager* soundMgr) {
    scoreMgr_ = scoreMgr;
    soundMgr_ = soundMgr;
}

void Board::reseedFactory(uint32_t seed) {
    factory_.reseed(seed);
}

void Board::reset() {
    for (int r = 0; r < BOARD_ROWS; ++r) {
        for (int c = 0; c < BOARD_COLS; ++c) {
            grid_[r][c] = 0;
        }
    }
    pieceStats_.fill(0);
    holdPiece_.reset();
    currentPiece_.reset();
    factory_.reset();

    canHoldThisTurn_ = true;
    gameOver_ = false;
    softDropping_ = false;
    dropAccumulator_ = 0.0f;
    lockTimer_ = 0.0f;
    lockResetCount_ = 0;
    isGrounded_ = false;
    tetrisBannerTimer_ = 0.0f;
    lineClearFlashTimer_ = 0.0f;
    lastLinesClearedCount_ = 0;

    spawnNextPiece();
}

void Board::spawnNextPiece() {
    currentPiece_ = factory_.createNextPiece();
    if (!currentPiece_) return;

    const int typeIdx = static_cast<int>(currentPiece_->getType());
    if (typeIdx >= 1 && typeIdx <= 7) {
        ++pieceStats_[typeIdx];
    }

    canHoldThisTurn_ = true;
    dropAccumulator_ = 0.0f;
    lockTimer_ = 0.0f;
    lockResetCount_ = 0;

    // Block Out check (TC-18): newly spawned piece collides with existing blocks
    if (checkCollision(*currentPiece_, currentPiece_->getX(), currentPiece_->getY())) {
        gameOver_ = true;
        if (soundMgr_) {
            soundMgr_->playSFX(SoundEvent::GameOver);
        }
        return;
    }

    onPieceMoved(false);
}

bool Board::checkCollision() const {
    if (!currentPiece_) return false;
    return checkCollision(*currentPiece_, currentPiece_->getX(), currentPiece_->getY());
}

bool Board::checkCollision(const Tetromino& piece, int testX, int testY) const {
    const auto cells = piece.getOccupiedCellsAt(testX, testY);
    for (const auto& cell : cells) {
        if (cell.x < 0 || cell.x >= BOARD_COLS) {
            return true; // Left or Right wall boundary
        }
        if (cell.y >= BOARD_ROWS) {
            return true; // Bottom floor boundary
        }
        if (cell.y >= 0 && grid_[cell.y][cell.x] != 0) {
            return true; // Fixed block collision (TC-08)
        }
    }
    return false;
}

void Board::recalculateGhostY() {
    if (!currentPiece_) {
        ghostY_ = 0;
        return;
    }
    int gy = currentPiece_->getY();
    while (!checkCollision(*currentPiece_, currentPiece_->getX(), gy + 1)) {
        ++gy;
    }
    ghostY_ = gy;
}

void Board::onPieceMoved(bool resetLockIfGrounded) {
    if (!currentPiece_) return;

    // Synchronize Ghost Piece immediately in update/move path (0-frame lag, fixing Round 1 Issue #2 / TC-15)
    recalculateGhostY();

    const bool nowGrounded = checkCollision(*currentPiece_, currentPiece_->getX(), currentPiece_->getY() + 1);
    if (nowGrounded) {
        if (resetLockIfGrounded && isGrounded_ && lockResetCount_ < MAX_LOCK_RESETS) {
            lockTimer_ = 0.0f;
            ++lockResetCount_;
        }
        isGrounded_ = true;
    } else {
        isGrounded_ = false;
        lockTimer_ = 0.0f;
    }
}

bool Board::moveHorizontal(int dx) {
    if (gameOver_ || !currentPiece_ || dx == 0) return false;

    const int targetX = currentPiece_->getX() + dx;
    const int targetY = currentPiece_->getY();
    if (checkCollision(*currentPiece_, targetX, targetY)) {
        return false;
    }
    currentPiece_->move(dx, 0);
    onPieceMoved(true);
    if (soundMgr_) {
        soundMgr_->playSFX(SoundEvent::Move);
    }
    return true;
}

bool Board::moveDown(bool fromSoftDrop) {
    if (gameOver_ || !currentPiece_) return false;

    const int targetX = currentPiece_->getX();
    const int targetY = currentPiece_->getY() + 1;
    if (checkCollision(*currentPiece_, targetX, targetY)) {
        isGrounded_ = true;
        return false;
    }
    currentPiece_->move(0, 1);
    if (fromSoftDrop && scoreMgr_) {
        scoreMgr_->addSoftDropPoints(1);
    }
    if (fromSoftDrop && soundMgr_) {
        soundMgr_->playSFX(SoundEvent::SoftDrop);
    }
    onPieceMoved(false);
    return true;
}

int Board::hardDrop() {
    if (gameOver_ || !currentPiece_) return 0;

    recalculateGhostY();
    const int droppedCells = std::max(0, ghostY_ - currentPiece_->getY());
    currentPiece_->setPosition(currentPiece_->getX(), ghostY_);

    if (scoreMgr_ && droppedCells > 0) {
        scoreMgr_->addHardDropPoints(droppedCells);
    }
    if (soundMgr_) {
        soundMgr_->playSFX(SoundEvent::HardDrop);
    }
    // Immediate lock with 0 delay (TC-03)
    lockCurrentPiece();
    return droppedCells;
}

bool Board::tryRotate(bool clockwise) {
    if (gameOver_ || !currentPiece_) return false;

    const int fromState = currentPiece_->getRotationState();
    auto candidate = currentPiece_->clone();
    if (clockwise) {
        candidate->rotateCW();
    } else {
        candidate->rotateCCW();
    }
    const int toState = candidate->getRotationState();

    // Test all 5 official SRS kick positions (dedicated I_KICK_TABLE for I-piece, TC-06 & TC-07)
    const auto kicks = getSRSKickOffsets(candidate->getType(), fromState, toState);
    for (const auto& kick : kicks) {
        const int testX = currentPiece_->getX() + kick.dx;
        const int testY = currentPiece_->getY() + kick.dy;
        if (!checkCollision(*candidate, testX, testY)) {
            candidate->setPosition(testX, testY);
            currentPiece_ = std::move(candidate);
            onPieceMoved(true);
            if (soundMgr_) {
                soundMgr_->playSFX(SoundEvent::Rotate);
            }
            return true;
        }
    }
    return false;
}

bool Board::rotateCW() {
    return tryRotate(true);
}

bool Board::rotateCCW() {
    return tryRotate(false);
}

bool Board::holdCurrentPiece() {
    if (gameOver_ || !currentPiece_ || !canHoldThisTurn_) {
        return false; // Anti-spam: at most 1 hold per turn (TC-13)
    }

    PieceType activeType = currentPiece_->getType();
    if (!holdPiece_) {
        holdPiece_ = TetrominoFactory::createPiece(activeType);
        holdPiece_->resetToSpawn();
        spawnNextPiece();
    } else {
        PieceType heldType = holdPiece_->getType();
        holdPiece_ = TetrominoFactory::createPiece(activeType);
        holdPiece_->resetToSpawn();

        currentPiece_ = TetrominoFactory::createPiece(heldType);
        currentPiece_->resetToSpawn();
        dropAccumulator_ = 0.0f;
        lockTimer_ = 0.0f;
        lockResetCount_ = 0;

        if (checkCollision(*currentPiece_, currentPiece_->getX(), currentPiece_->getY())) {
            gameOver_ = true;
            if (soundMgr_) soundMgr_->playSFX(SoundEvent::GameOver);
            return true;
        }
        onPieceMoved(false);
    }

    canHoldThisTurn_ = false;
    if (soundMgr_) {
        soundMgr_->playSFX(SoundEvent::Hold);
    }
    return true;
}

void Board::mergePiece() {
    if (!currentPiece_) return;
    const int colorCode = static_cast<int>(currentPiece_->getType());
    bool anyVisible = false;
    for (const auto& cell : currentPiece_->getOccupiedCells()) {
        if (cell.y >= 0 && cell.y < BOARD_ROWS && cell.x >= 0 && cell.x < BOARD_COLS) {
            grid_[cell.y][cell.x] = colorCode;
            anyVisible = true;
        }
    }
    if (!anyVisible) {
        // Lock out above ceiling
        gameOver_ = true;
    }
}

int Board::clearFullLines() {
    int cleared = 0;
    int writeRow = BOARD_ROWS - 1;

    for (int readRow = BOARD_ROWS - 1; readRow >= 0; --readRow) {
        bool full = true;
        for (int col = 0; col < BOARD_COLS; ++col) {
            if (grid_[readRow][col] == 0) {
                full = false;
                break;
            }
        }
        if (full) {
            ++cleared;
        } else {
            if (writeRow != readRow) {
                for (int col = 0; col < BOARD_COLS; ++col) {
                    grid_[writeRow][col] = grid_[readRow][col];
                }
            }
            --writeRow;
        }
    }

    for (int r = writeRow; r >= 0; --r) {
        for (int col = 0; col < BOARD_COLS; ++col) {
            grid_[r][col] = 0;
        }
    }

    return cleared;
}

void Board::lockCurrentPiece() {
    if (!currentPiece_ || gameOver_) return;

    const int prevLevel = scoreMgr_ ? scoreMgr_->getCurrentLevel() : 1;
    mergePiece();
    if (gameOver_) {
        if (soundMgr_) soundMgr_->playSFX(SoundEvent::GameOver);
        return;
    }

    const int cleared = clearFullLines();
    lastLinesClearedCount_ = cleared;

    if (cleared > 0) {
        lineClearFlashTimer_ = 0.25f;
        if (cleared >= 4) {
            tetrisBannerTimer_ = 1.40f;
            if (soundMgr_) soundMgr_->playSFX(SoundEvent::TetrisClear);
        } else {
            if (soundMgr_) soundMgr_->playSFX(SoundEvent::LineClear);
        }
        if (scoreMgr_) {
            scoreMgr_->addLines(cleared);
            if (scoreMgr_->getCurrentLevel() > prevLevel && soundMgr_) {
                soundMgr_->playSFX(SoundEvent::LevelUp);
            }
        }
    } else {
        if (scoreMgr_) {
            scoreMgr_->onPieceLockedWithoutClear();
        }
        if (soundMgr_) {
            soundMgr_->playSFX(SoundEvent::Lock);
        }
    }

    spawnNextPiece();
}

void Board::update(float dt) {
    if (gameOver_ || !currentPiece_) return;

    if (tetrisBannerTimer_ > 0.0f) {
        tetrisBannerTimer_ = std::max(0.0f, tetrisBannerTimer_ - dt);
    }
    if (lineClearFlashTimer_ > 0.0f) {
        lineClearFlashTimer_ = std::max(0.0f, lineClearFlashTimer_ - dt);
    }

    const float baseInterval = scoreMgr_ ? scoreMgr_->getDropSpeed() : 0.80f;
    // Soft Drop falls 10x faster than normal gravity (TC-02)
    const float activeInterval = softDropping_
        ? (baseInterval / SOFT_DROP_MULTIPLIER)
        : baseInterval;

    if (!isGrounded_) {
        dropAccumulator_ += dt;
        while (dropAccumulator_ >= activeInterval && !isGrounded_ && !gameOver_) {
            dropAccumulator_ -= activeInterval;
            moveDown(softDropping_);
        }
    }

    // Re-evaluate grounded status and handle 500ms Lock Delay (TC-09)
    const bool groundedNow = checkCollision(*currentPiece_, currentPiece_->getX(), currentPiece_->getY() + 1);
    if (groundedNow) {
        isGrounded_ = true;
        lockTimer_ += dt;
        if (lockTimer_ >= LOCK_DELAY_SECONDS) {
            lockCurrentPiece();
        }
    } else {
        isGrounded_ = false;
        lockTimer_ = 0.0f;
    }
}

int Board::getCell(int row, int col) const {
    if (row < 0 || row >= BOARD_ROWS || col < 0 || col >= BOARD_COLS) {
        return 0;
    }
    return grid_[row][col];
}

int Board::getPieceStat(PieceType type) const {
    const int idx = static_cast<int>(type);
    if (idx < 1 || idx > 7) return 0;
    return pieceStats_[idx];
}

std::vector<PieceType> Board::getNextQueue(size_t count) {
    return factory_.peekNext(count);
}

void Board::setCellForTest(int row, int col, PieceType type) {
    if (row >= 0 && row < BOARD_ROWS && col >= 0 && col < BOARD_COLS) {
        grid_[row][col] = static_cast<int>(type);
    }
    recalculateGhostY();
}

void Board::clearGridForTest() {
    for (int r = 0; r < BOARD_ROWS; ++r) {
        for (int c = 0; c < BOARD_COLS; ++c) {
            grid_[r][c] = 0;
        }
    }
    gameOver_ = false;
    recalculateGhostY();
}

void Board::spawnSpecificPieceForTest(PieceType type, int x, int y) {
    currentPiece_ = TetrominoFactory::createPiece(type);
    currentPiece_->setPosition(x, y);
    canHoldThisTurn_ = true;
    dropAccumulator_ = 0.0f;
    lockTimer_ = 0.0f;
    lockResetCount_ = 0;
    gameOver_ = checkCollision(*currentPiece_, x, y);
    onPieceMoved(false);
}

} // namespace tetris
