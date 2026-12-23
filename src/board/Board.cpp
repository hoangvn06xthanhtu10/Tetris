#include "board/Board.h"
#include <algorithm>
#include <cmath>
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

void Board::setBlitzMode(bool enabled) {
    blitzMode_ = enabled;
}

void Board::reset() {
    for (int r = 0; r < BOARD_ROWS; ++r) {
        for (int c = 0; c < BOARD_COLS; ++c) {
            grid_[r][c] = 0;
            powerUpGrid_[r][c] = PowerUpType::None;
        }
    }
    pieceStats_.fill(0);
    holdPiece_.reset();
    holdPiece2_.reset();
    currentPiece_.reset();
    activePowerUpType_ = PowerUpType::None;
    activePowerUpCellIdx_ = -1;
    holdPowerUpType_ = PowerUpType::None;
    holdPowerUpCellIdx_ = -1;
    hold2PowerUpType_ = PowerUpType::None;
    hold2PowerUpCellIdx_ = -1;
    factory_.reset();

    piecesSpawnedSincePowerUp_ = 0;
    nextPowerUpCycleIdx_ = 0;
    frenzyCharge_ = 0.0f;
    frenzyActive_ = false;
    frenzyTimer_ = 0.0f;
    frenzyDuration_ = BLITZ_FRENZY_DURATION_SECONDS;
    pendingTimeBonusSec_ = 0.0f;
    powerUpsTriggeredCount_ = 0;
    powerUpPopupTimer_ = 0.0f;
    powerUpPopupDuration_ = 1.35f;
    powerUpPopupType_ = PowerUpType::None;
    lastClearWasBackToBack_ = false;
    if (scoreMgr_) {
        scoreMgr_->setFrenzyScoreBonus(false);
    }

    canHoldThisTurn_ = true;
    gameOver_ = false;
    softDropping_ = false;
    dropAccumulator_ = 0.0f;
    lockTimer_ = 0.0f;
    lockResetCount_ = 0;
    isGrounded_ = false;
    tetrisBannerTimer_ = 0.0f;
    tetrisBannerDuration_ = 1.40f;
    lineClearFlashTimer_ = 0.0f;
    lineClearFlashDuration_ = 0.45f;
    lineClearPopupTimer_ = 0.0f;
    lineClearPopupDuration_ = 1.05f;
    boardShakeTimer_ = 0.0f;
    boardShakeDuration_ = 0.0f;
    boardShakeIntensity_ = 0.0f;
    lastLinesClearedCount_ = 0;
    lastClearPointsAwarded_ = 0;
    lastClearComboSnapshot_ = 0;
    lastClearPopupAnchorRow_ = 10.0f;
    activeClearEffects_.clear();
    clearParticles_.clear();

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

    // Assign signature EA Tetris Blitz power-ups fairly every 4 pieces (Magnet -> TimeShift -> Super7)
    activePowerUpType_ = PowerUpType::None;
    activePowerUpCellIdx_ = -1;
    if (blitzMode_) {
        ++piecesSpawnedSincePowerUp_;
        if (piecesSpawnedSincePowerUp_ >= 4) {
            piecesSpawnedSincePowerUp_ = 0;
            static constexpr std::array<PowerUpType, 3> kCycle = {
                PowerUpType::Magnet, PowerUpType::TimeShift, PowerUpType::Super7
            };
            activePowerUpType_ = kCycle[static_cast<size_t>(nextPowerUpCycleIdx_ % 3)];
            ++nextPowerUpCycleIdx_;
            activePowerUpCellIdx_ = 1 + static_cast<int>(nextFxRandom01() * 2.0f);
            if (activePowerUpCellIdx_ > 3) activePowerUpCellIdx_ = 3;
        }
    }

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
    PowerUpType activePU = activePowerUpType_;
    int activePUIdx = activePowerUpCellIdx_;

    if (blitzMode_) {
        // EA Tetris Blitz 2-Slot Hold & Cycle mechanic
        if (!holdPiece_) {
            holdPiece_ = TetrominoFactory::createPiece(activeType);
            holdPiece_->resetToSpawn();
            holdPowerUpType_ = activePU;
            holdPowerUpCellIdx_ = activePUIdx;
            spawnNextPiece();
        } else if (!holdPiece2_) {
            holdPiece2_ = std::move(holdPiece_);
            hold2PowerUpType_ = holdPowerUpType_;
            hold2PowerUpCellIdx_ = holdPowerUpCellIdx_;

            holdPiece_ = TetrominoFactory::createPiece(activeType);
            holdPiece_->resetToSpawn();
            holdPowerUpType_ = activePU;
            holdPowerUpCellIdx_ = activePUIdx;
            spawnNextPiece();
        } else {
            // Rotate: active -> slot1 -> slot2 -> active
            PieceType outType = holdPiece2_->getType();
            PowerUpType outPU = hold2PowerUpType_;
            int outPUIdx = hold2PowerUpCellIdx_;

            holdPiece2_ = std::move(holdPiece_);
            hold2PowerUpType_ = holdPowerUpType_;
            hold2PowerUpCellIdx_ = holdPowerUpCellIdx_;

            holdPiece_ = TetrominoFactory::createPiece(activeType);
            holdPiece_->resetToSpawn();
            holdPowerUpType_ = activePU;
            holdPowerUpCellIdx_ = activePUIdx;

            currentPiece_ = TetrominoFactory::createPiece(outType);
            currentPiece_->resetToSpawn();
            activePowerUpType_ = outPU;
            activePowerUpCellIdx_ = outPUIdx;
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
    } else {
        // Classic 1-Slot Hold mechanic
        if (!holdPiece_) {
            holdPiece_ = TetrominoFactory::createPiece(activeType);
            holdPiece_->resetToSpawn();
            holdPowerUpType_ = activePU;
            holdPowerUpCellIdx_ = activePUIdx;
            spawnNextPiece();
        } else {
            PieceType heldType = holdPiece_->getType();
            PowerUpType heldPU = holdPowerUpType_;
            int heldPUIdx = holdPowerUpCellIdx_;
            holdPiece_ = TetrominoFactory::createPiece(activeType);
            holdPiece_->resetToSpawn();
            holdPowerUpType_ = activePU;
            holdPowerUpCellIdx_ = activePUIdx;

            currentPiece_ = TetrominoFactory::createPiece(heldType);
            currentPiece_->resetToSpawn();
            activePowerUpType_ = heldPU;
            activePowerUpCellIdx_ = heldPUIdx;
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
    const auto cells = currentPiece_->getOccupiedCells();
    bool anyVisible = false;
    for (size_t i = 0; i < cells.size(); ++i) {
        const auto& cell = cells[i];
        if (cell.y >= 0 && cell.y < BOARD_ROWS && cell.x >= 0 && cell.x < BOARD_COLS) {
            grid_[cell.y][cell.x] = colorCode;
            if (activePowerUpType_ != PowerUpType::None && static_cast<int>(i) == activePowerUpCellIdx_) {
                powerUpGrid_[cell.y][cell.x] = activePowerUpType_;
            }
            anyVisible = true;
        }
    }
    activePowerUpType_ = PowerUpType::None;
    activePowerUpCellIdx_ = -1;
    if (!anyVisible) {
        // Lock out above ceiling
        gameOver_ = true;
    }
}

float Board::nextFxRandom01() {
    // Fast xorshift32 PRNG for deterministic, smooth visual debris particles
    uint32_t x = fxRngState_;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    fxRngState_ = (x == 0) ? 0x51A7BEEFu : x;
    return static_cast<float>(fxRngState_ & 0x00FFFFFFu) / static_cast<float>(0x01000000u);
}

int Board::clearFullLinesInternal(std::vector<ClearedLineEffect>* outCleared,
                                  std::vector<PowerUpType>* outTriggeredPowerUps) {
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
            if (outCleared) {
                ClearedLineEffect fx;
                fx.row = readRow;
                for (int col = 0; col < BOARD_COLS; ++col) {
                    fx.colors[col] = grid_[readRow][col];
                }
                outCleared->push_back(fx);
            }
            if (outTriggeredPowerUps) {
                for (int col = 0; col < BOARD_COLS; ++col) {
                    if (powerUpGrid_[readRow][col] != PowerUpType::None) {
                        outTriggeredPowerUps->push_back(powerUpGrid_[readRow][col]);
                    }
                }
            }
            ++cleared;
        } else {
            if (writeRow != readRow) {
                for (int col = 0; col < BOARD_COLS; ++col) {
                    grid_[writeRow][col] = grid_[readRow][col];
                    powerUpGrid_[writeRow][col] = powerUpGrid_[readRow][col];
                }
            }
            --writeRow;
        }
    }

    for (int r = writeRow; r >= 0; --r) {
        for (int col = 0; col < BOARD_COLS; ++col) {
            grid_[r][col] = 0;
            powerUpGrid_[r][col] = PowerUpType::None;
        }
    }

    return cleared;
}

int Board::clearFullLines() {
    return clearFullLinesInternal(nullptr, nullptr);
}

void Board::addFrenzyCharge(float delta) {
    if (!blitzMode_ || delta <= 0.0f) return;
    if (frenzyActive_) {
        frenzyTimer_ = std::min(frenzyDuration_, frenzyTimer_ + delta * 1.4f);
        return;
    }
    frenzyCharge_ = std::min(1.0f, frenzyCharge_ + delta);
    if (frenzyCharge_ >= 1.0f) {
        frenzyActive_ = true;
        frenzyTimer_ = frenzyDuration_;
        if (scoreMgr_) {
            scoreMgr_->setFrenzyScoreBonus(true);
            scoreMgr_->boostBlitzMultiplier(2);
        }
        if (soundMgr_) {
            soundMgr_->playSFX(SoundEvent::LevelUp);
        }
    }
}

void Board::applyMagnetGravity() {
    for (int col = 0; col < BOARD_COLS; ++col) {
        int writeRow = BOARD_ROWS - 1;
        for (int readRow = BOARD_ROWS - 1; readRow >= 0; --readRow) {
            if (grid_[readRow][col] != 0) {
                if (writeRow != readRow) {
                    grid_[writeRow][col] = grid_[readRow][col];
                    powerUpGrid_[writeRow][col] = powerUpGrid_[readRow][col];
                    grid_[readRow][col] = 0;
                    powerUpGrid_[readRow][col] = PowerUpType::None;
                }
                --writeRow;
            }
        }
    }
    std::vector<ClearedLineEffect> magCleared;
    const int bonusCleared = clearFullLinesInternal(&magCleared, nullptr);
    if (bonusCleared > 0) {
        int pts = scoreMgr_ ? scoreMgr_->addLines(bonusCleared) : (bonusCleared * 200);
        triggerLineClearEffects(magCleared, pts, scoreMgr_ ? std::max(0, scoreMgr_->getCombo()) : 0);
        addFrenzyCharge(0.18f * static_cast<float>(bonusCleared));
    }
    if (scoreMgr_) {
        scoreMgr_->addBonusPoints(300 * scoreMgr_->getBlitzMultiplier());
    }
}

void Board::applySuper7Blast() {
    std::vector<ClearedLineEffect> blasted;
    int removed = 0;
    for (int r = BOARD_ROWS - 1; r >= 0 && removed < 3; --r) {
        bool hasBlock = false;
        for (int c = 0; c < BOARD_COLS; ++c) {
            if (grid_[r][c] != 0) {
                hasBlock = true;
                break;
            }
        }
        if (hasBlock) {
            ClearedLineEffect fx;
            fx.row = r;
            for (int c = 0; c < BOARD_COLS; ++c) {
                fx.colors[c] = (grid_[r][c] != 0) ? grid_[r][c] : static_cast<int>(PieceType::T);
                grid_[r][c] = 0;
                powerUpGrid_[r][c] = PowerUpType::None;
            }
            blasted.push_back(fx);
            ++removed;
        }
    }
    int writeRow = BOARD_ROWS - 1;
    for (int readRow = BOARD_ROWS - 1; readRow >= 0; --readRow) {
        bool empty = true;
        for (int c = 0; c < BOARD_COLS; ++c) {
            if (grid_[readRow][c] != 0) { empty = false; break; }
        }
        if (!empty) {
            if (writeRow != readRow) {
                for (int c = 0; c < BOARD_COLS; ++c) {
                    grid_[writeRow][c] = grid_[readRow][c];
                    powerUpGrid_[writeRow][c] = powerUpGrid_[readRow][c];
                    grid_[readRow][c] = 0;
                    powerUpGrid_[readRow][c] = PowerUpType::None;
                }
            }
            --writeRow;
        }
    }
    if (scoreMgr_) {
        scoreMgr_->boostBlitzMultiplier(3);
        scoreMgr_->addBonusPoints(700 * scoreMgr_->getBlitzMultiplier());
    }
    if (!blasted.empty()) {
        triggerLineClearEffects(blasted, scoreMgr_ ? (700 * scoreMgr_->getBlitzMultiplier()) : 700, 0);
    }
    addFrenzyCharge(0.35f);
}

void Board::executePowerUp(PowerUpType type) {
    if (type == PowerUpType::None) return;
    ++powerUpsTriggeredCount_;
    powerUpPopupType_ = type;
    powerUpPopupDuration_ = 1.45f;
    powerUpPopupTimer_ = powerUpPopupDuration_;

    switch (type) {
        case PowerUpType::Magnet:
            applyMagnetGravity();
            if (soundMgr_) soundMgr_->playSFX(SoundEvent::TetrisClear);
            break;
        case PowerUpType::TimeShift:
            pendingTimeBonusSec_ += BLITZ_TIMESHIFT_BONUS_SECONDS;
            if (scoreMgr_) scoreMgr_->boostBlitzMultiplier(1);
            if (soundMgr_) soundMgr_->playSFX(SoundEvent::LevelUp);
            break;
        case PowerUpType::Super7:
            applySuper7Blast();
            if (soundMgr_) soundMgr_->playSFX(SoundEvent::TetrisClear);
            break;
        default:
            break;
    }
}

float Board::consumePendingTimeBonus() {
    float bonus = pendingTimeBonusSec_;
    pendingTimeBonusSec_ = 0.0f;
    return bonus;
}

void Board::triggerLineClearEffects(const std::vector<ClearedLineEffect>& clearedRows,
                                    int pointsAwarded, int comboCount) {
    if (clearedRows.empty()) return;

    const int count = static_cast<int>(clearedRows.size());
    const bool isTetris = (count >= 4);

    activeClearEffects_ = clearedRows;
    lineClearFlashDuration_ = isTetris ? 0.62f : (0.42f + 0.05f * static_cast<float>(count - 1));
    lineClearFlashTimer_ = lineClearFlashDuration_;

    lineClearPopupDuration_ = isTetris ? 1.45f : 1.05f;
    lineClearPopupTimer_ = lineClearPopupDuration_;
    lastClearPointsAwarded_ = pointsAwarded;
    lastClearComboSnapshot_ = comboCount;

    float rowSum = 0.0f;
    for (const auto& fx : clearedRows) {
        rowSum += static_cast<float>(fx.row);
    }
    lastClearPopupAnchorRow_ = rowSum / static_cast<float>(count);

    // Subtle micro board shake proportional to lines cleared
    boardShakeDuration_ = isTetris ? 0.30f : (0.14f + 0.04f * static_cast<float>(count - 1));
    boardShakeTimer_ = boardShakeDuration_;
    boardShakeIntensity_ = isTetris ? 7.0f : (1.8f + 1.3f * static_cast<float>(count - 1));

    // Spawn crisp glowing shatter sparks from each cleared cell (board-local 32px cell space)
    constexpr float kCellPx = 32.0f;
    constexpr float kBoardCenterPx = static_cast<float>(BOARD_COLS) * kCellPx * 0.5f;
    const int particlesPerCell = isTetris ? 3 : 2;

    for (const auto& fx : clearedRows) {
        const float rowCenterY = (static_cast<float>(fx.row) + 0.5f) * kCellPx;
        for (int col = 0; col < BOARD_COLS; ++col) {
            const float cellCenterX = (static_cast<float>(col) + 0.5f) * kCellPx;
            const Color baseCol = getGuidelineColor(static_cast<PieceType>(fx.colors[col]));
            const float sideDir = (cellCenterX >= kBoardCenterPx) ? 1.0f : -1.0f;

            for (int p = 0; p < particlesPerCell; ++p) {
                LineClearParticle pt;
                pt.x = cellCenterX + (nextFxRandom01() - 0.5f) * (kCellPx * 0.78f);
                pt.y = rowCenterY + (nextFxRandom01() - 0.5f) * (kCellPx * 0.55f);
                const float speedBoost = isTetris ? 1.35f : (0.95f + 0.12f * static_cast<float>(count - 1));
                pt.vx = (sideDir * (55.0f + nextFxRandom01() * 165.0f) + (nextFxRandom01() - 0.5f) * 80.0f) * speedBoost;
                pt.vy = (-110.0f - nextFxRandom01() * 190.0f) * speedBoost;
                pt.size = (isTetris ? 2.4f : 2.0f) + nextFxRandom01() * 2.2f;
                pt.maxLife = (isTetris ? 0.55f : 0.38f) + nextFxRandom01() * 0.30f;
                pt.life = pt.maxLife;
                // Mix crisp HUST gold / ivory sparks with piece-colored shards
                const float sparkRoll = nextFxRandom01();
                if (sparkRoll > 0.72f) {
                    pt.color = Color{0xFF, 0xFA, 0xE6, 255};
                } else if (sparkRoll > 0.45f) {
                    pt.color = Color{0xF3, 0xC1, 0x08, 255};
                } else {
                    pt.color = baseCol;
                }
                clearParticles_.push_back(pt);
            }
        }
    }

    // Safety cap to keep rendering silky smooth on rapid back-to-back clears
    constexpr size_t kMaxParticles = 420;
    if (clearParticles_.size() > kMaxParticles) {
        clearParticles_.erase(clearParticles_.begin(),
                              clearParticles_.begin() + static_cast<ptrdiff_t>(clearParticles_.size() - kMaxParticles));
    }
}

void Board::lockCurrentPiece() {
    if (!currentPiece_ || gameOver_) return;

    const int prevLevel = scoreMgr_ ? scoreMgr_->getCurrentLevel() : 1;
    mergePiece();
    if (gameOver_) {
        if (soundMgr_) soundMgr_->playSFX(SoundEvent::GameOver);
        return;
    }

    std::vector<ClearedLineEffect> clearedRows;
    std::vector<PowerUpType> triggeredPowerUps;
    const int cleared = clearFullLinesInternal(&clearedRows, &triggeredPowerUps);
    lastLinesClearedCount_ = cleared;
    lastClearWasBackToBack_ = false;

    if (cleared > 0) {
        int pointsAwarded = 0;
        int comboCount = 0;
        if (cleared >= 4) {
            tetrisBannerDuration_ = 1.45f;
            tetrisBannerTimer_ = tetrisBannerDuration_;
            if (soundMgr_) soundMgr_->playSFX(SoundEvent::TetrisClear);
        } else {
            if (soundMgr_) soundMgr_->playSFX(SoundEvent::LineClear);
        }
        if (scoreMgr_) {
            pointsAwarded = scoreMgr_->addLines(cleared);
            lastClearWasBackToBack_ = scoreMgr_->isLastClearBackToBack();
            comboCount = std::max(0, scoreMgr_->getCombo());
            if (!blitzMode_ && scoreMgr_->getCurrentLevel() > prevLevel && soundMgr_) {
                soundMgr_->playSFX(SoundEvent::LevelUp);
            }
        } else {
            constexpr int kBasePts[5] = {0, 100, 300, 500, 800};
            pointsAwarded = (cleared >= 1 && cleared <= 4) ? kBasePts[cleared] : 0;
        }
        triggerLineClearEffects(clearedRows, pointsAwarded, comboCount);

        // Charge twin Blitz Frenzy side meters
        if (blitzMode_) {
            float chargeGain = (cleared == 1) ? 0.14f : (cleared == 2) ? 0.26f : (cleared == 3) ? 0.38f : 0.55f;
            if (lastClearWasBackToBack_) chargeGain += 0.15f;
            addFrenzyCharge(chargeGain);
        }

        // Trigger any Power-Up minos present in the cleared rows
        for (PowerUpType pu : triggeredPowerUps) {
            executePowerUp(pu);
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
    if (tetrisBannerTimer_ > 0.0f) {
        tetrisBannerTimer_ = std::max(0.0f, tetrisBannerTimer_ - dt);
    }
    if (lineClearFlashTimer_ > 0.0f) {
        lineClearFlashTimer_ = std::max(0.0f, lineClearFlashTimer_ - dt);
        if (lineClearFlashTimer_ <= 0.0f) {
            activeClearEffects_.clear();
        }
    }
    if (lineClearPopupTimer_ > 0.0f) {
        lineClearPopupTimer_ = std::max(0.0f, lineClearPopupTimer_ - dt);
    }
    if (boardShakeTimer_ > 0.0f) {
        boardShakeTimer_ = std::max(0.0f, boardShakeTimer_ - dt);
    }
    if (powerUpPopupTimer_ > 0.0f) {
        powerUpPopupTimer_ = std::max(0.0f, powerUpPopupTimer_ - dt);
    }
    if (blitzMode_ && frenzyActive_) {
        frenzyTimer_ = std::max(0.0f, frenzyTimer_ - dt);
        frenzyCharge_ = (frenzyDuration_ > 0.0f) ? (frenzyTimer_ / frenzyDuration_) : 0.0f;
        if (frenzyTimer_ <= 0.0f) {
            frenzyActive_ = false;
            frenzyCharge_ = 0.0f;
            if (scoreMgr_) {
                scoreMgr_->setFrenzyScoreBonus(false);
            }
        }
    }
    if (!clearParticles_.empty()) {
        for (auto& pt : clearParticles_) {
            pt.life -= dt;
            if (pt.life > 0.0f) {
                pt.x += pt.vx * dt;
                pt.y += pt.vy * dt;
                pt.vx *= std::max(0.0f, 1.0f - 2.2f * dt);
                pt.vy += 460.0f * dt; // Arcade gravity arc
            }
        }
        clearParticles_.erase(
            std::remove_if(clearParticles_.begin(), clearParticles_.end(),
                           [](const LineClearParticle& p) { return p.life <= 0.0f; }),
            clearParticles_.end()
        );
    }

    if (gameOver_ || !currentPiece_) return;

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

PowerUpType Board::getPowerUpCell(int row, int col) const {
    if (row < 0 || row >= BOARD_ROWS || col < 0 || col >= BOARD_COLS) {
        return PowerUpType::None;
    }
    return powerUpGrid_[row][col];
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

void Board::setPowerUpCellForTest(int row, int col, PowerUpType powerUp) {
    if (row >= 0 && row < BOARD_ROWS && col >= 0 && col < BOARD_COLS) {
        powerUpGrid_[row][col] = powerUp;
    }
}

void Board::setFrenzyStateForTest(bool active, float chargeOrTimer) {
    frenzyActive_ = active;
    if (active) {
        frenzyTimer_ = std::clamp(chargeOrTimer, 0.0f, frenzyDuration_);
        frenzyCharge_ = (frenzyDuration_ > 0.0f) ? (frenzyTimer_ / frenzyDuration_) : 0.0f;
    } else {
        frenzyTimer_ = 0.0f;
        frenzyCharge_ = std::clamp(chargeOrTimer, 0.0f, 1.0f);
    }
    if (scoreMgr_) {
        scoreMgr_->setFrenzyScoreBonus(active);
    }
}

void Board::clearGridForTest() {
    for (int r = 0; r < BOARD_ROWS; ++r) {
        for (int c = 0; c < BOARD_COLS; ++c) {
            grid_[r][c] = 0;
            powerUpGrid_[r][c] = PowerUpType::None;
        }
    }
    gameOver_ = false;
    recalculateGhostY();
}

void Board::spawnSpecificPieceForTest(PieceType type, int x, int y, PowerUpType powerUp, int cellIdx) {
    currentPiece_ = TetrominoFactory::createPiece(type);
    currentPiece_->setPosition(x, y);
    activePowerUpType_ = powerUp;
    activePowerUpCellIdx_ = (powerUp != PowerUpType::None) ? cellIdx : -1;
    canHoldThisTurn_ = true;
    dropAccumulator_ = 0.0f;
    lockTimer_ = 0.0f;
    lockResetCount_ = 0;
    gameOver_ = checkCollision(*currentPiece_, x, y);
    onPieceMoved(false);
}

} // namespace tetris
