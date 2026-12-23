#pragma once

#include <array>
#include <cstdint>
#include <memory>
#include <vector>
#include "core/Types.h"
#include "entities/Tetromino.h"
#include "factory/TetrominoFactory.h"

namespace tetris {

class ScoreManager;
class SoundManager;

struct ClearedLineEffect {
    int row = 0;
    std::array<int, BOARD_COLS> colors{};
};

struct LineClearParticle {
    float x = 0.0f;       // Board-local X in virtual pixels
    float y = 0.0f;       // Board-local Y in virtual pixels
    float vx = 0.0f;      // Velocity X (px/s)
    float vy = 0.0f;      // Velocity Y (px/s)
    float size = 5.0f;    // Visual particle size (px)
    float life = 0.0f;    // Remaining lifetime (s)
    float maxLife = 0.5f; // Total lifetime (s)
    Color color{};
};

// Encapsulated 10x20 Playfield Matrix & Core Gameplay Mechanics (Slide 12, 13, 14)
class Board {
private:
    int grid_[BOARD_ROWS][BOARD_COLS]{};
    PowerUpType powerUpGrid_[BOARD_ROWS][BOARD_COLS]{};
    std::unique_ptr<Tetromino> currentPiece_;
    std::unique_ptr<Tetromino> holdPiece_;
    std::unique_ptr<Tetromino> holdPiece2_; // Secondary Hold slot for EA Tetris Blitz mode
    PowerUpType activePowerUpType_ = PowerUpType::None;
    int activePowerUpCellIdx_ = -1;
    PowerUpType holdPowerUpType_ = PowerUpType::None;
    int holdPowerUpCellIdx_ = -1;
    PowerUpType hold2PowerUpType_ = PowerUpType::None;
    int hold2PowerUpCellIdx_ = -1;
    TetrominoFactory factory_;

    bool blitzMode_ = false;
    int piecesSpawnedSincePowerUp_ = 0;
    int nextPowerUpCycleIdx_ = 0;

    // EA Tetris Blitz Frenzy Mode (twin side charge meters + 10s overdrive)
    float frenzyCharge_ = 0.0f;   // 0.0..1.0
    bool frenzyActive_ = false;
    float frenzyTimer_ = 0.0f;
    float frenzyDuration_ = BLITZ_FRENZY_DURATION_SECONDS;

    // Pending TimeShift bonus drained by GameEngine
    float pendingTimeBonusSec_ = 0.0f;
    int powerUpsTriggeredCount_ = 0;

    // Power-up & Frenzy callout popup state (upper board zone)
    float powerUpPopupTimer_ = 0.0f;
    float powerUpPopupDuration_ = 1.35f;
    PowerUpType powerUpPopupType_ = PowerUpType::None;
    bool lastClearWasBackToBack_ = false;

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

    // Visual feedback timers & line-clear VFX state
    float tetrisBannerTimer_ = 0.0f;
    float tetrisBannerDuration_ = 1.40f;
    float lineClearFlashTimer_ = 0.0f;
    float lineClearFlashDuration_ = 0.45f;
    float lineClearPopupTimer_ = 0.0f;
    float lineClearPopupDuration_ = 1.05f;
    float boardShakeTimer_ = 0.0f;
    float boardShakeDuration_ = 0.0f;
    float boardShakeIntensity_ = 0.0f;
    int lastLinesClearedCount_ = 0;
    int lastClearPointsAwarded_ = 0;
    int lastClearComboSnapshot_ = 0;
    float lastClearPopupAnchorRow_ = 10.0f;
    uint32_t fxRngState_ = 0x51A7BEEFu;
    std::vector<ClearedLineEffect> activeClearEffects_;
    std::vector<LineClearParticle> clearParticles_;

    // Piece spawn statistics (I, O, T, S, Z, J, L) for left-column "THONG KE" panel
    std::array<int, 8> pieceStats_{};

    void spawnNextPiece();
    void onPieceMoved(bool resetLockIfGrounded);
    void recalculateGhostY();
    void lockCurrentPiece();
    bool tryRotate(bool clockwise);
    int clearFullLinesInternal(std::vector<ClearedLineEffect>* outCleared,
                               std::vector<PowerUpType>* outTriggeredPowerUps = nullptr);
    void triggerLineClearEffects(const std::vector<ClearedLineEffect>& clearedRows, int pointsAwarded, int comboCount);
    void executePowerUp(PowerUpType type);
    void applyMagnetGravity();
    void applySuper7Blast();
    void addFrenzyCharge(float delta);
    float nextFxRandom01();

public:
    Board(ScoreManager* scoreMgr = nullptr, SoundManager* soundMgr = nullptr);

    void reset();
    void setBlitzMode(bool enabled);
    bool isBlitzMode() const { return blitzMode_; }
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
    PowerUpType getPowerUpCell(int row, int col) const;
    const Tetromino* getCurrentPiece() const { return currentPiece_.get(); }
    const Tetromino* getHoldPiece() const { return holdPiece_.get(); }
    const Tetromino* getHoldPiece2() const { return holdPiece2_.get(); }
    PowerUpType getActivePowerUpType() const { return activePowerUpType_; }
    int getActivePowerUpCellIdx() const { return activePowerUpCellIdx_; }
    PowerUpType getHoldPowerUpType() const { return holdPowerUpType_; }
    PowerUpType getHold2PowerUpType() const { return hold2PowerUpType_; }
    float getFrenzyCharge() const { return frenzyCharge_; }
    bool isFrenzyActive() const { return frenzyActive_; }
    float getFrenzyTimer() const { return frenzyTimer_; }
    float getFrenzyDuration() const { return frenzyDuration_; }
    float consumePendingTimeBonus();
    int getPowerUpsTriggeredCount() const { return powerUpsTriggeredCount_; }
    float getPowerUpPopupTimer() const { return powerUpPopupTimer_; }
    float getPowerUpPopupDuration() const { return powerUpPopupDuration_; }
    PowerUpType getPowerUpPopupType() const { return powerUpPopupType_; }
    bool isLastClearBackToBack() const { return lastClearWasBackToBack_; }
    int getGhostY() const { return ghostY_; }
    bool canHold() const { return canHoldThisTurn_; }
    bool isGameOver() const { return gameOver_; }
    bool isGrounded() const { return isGrounded_; }
    float getLockTimer() const { return lockTimer_; }
    float getTetrisBannerTimer() const { return tetrisBannerTimer_; }
    float getTetrisBannerDuration() const { return tetrisBannerDuration_; }
    float getLineClearFlashTimer() const { return lineClearFlashTimer_; }
    float getLineClearFlashDuration() const { return lineClearFlashDuration_; }
    float getLineClearPopupTimer() const { return lineClearPopupTimer_; }
    float getLineClearPopupDuration() const { return lineClearPopupDuration_; }
    float getBoardShakeTimer() const { return boardShakeTimer_; }
    float getBoardShakeDuration() const { return boardShakeDuration_; }
    float getBoardShakeIntensity() const { return boardShakeIntensity_; }
    int getLastLinesClearedCount() const { return lastLinesClearedCount_; }
    int getLastClearPointsAwarded() const { return lastClearPointsAwarded_; }
    int getLastClearComboSnapshot() const { return lastClearComboSnapshot_; }
    float getLastClearPopupAnchorRow() const { return lastClearPopupAnchorRow_; }
    const std::vector<ClearedLineEffect>& getActiveClearEffects() const { return activeClearEffects_; }
    const std::vector<LineClearParticle>& getClearParticles() const { return clearParticles_; }
    int getPieceStat(PieceType type) const;
    std::vector<PieceType> getNextQueue(size_t count = NEXT_QUEUE_SIZE);

    // Controlled test helpers for unit/boundary test fixtures
    void setCellForTest(int row, int col, PieceType type);
    void setPowerUpCellForTest(int row, int col, PowerUpType powerUp);
    void setFrenzyStateForTest(bool active, float chargeOrTimer);
    void clearGridForTest();
    void spawnSpecificPieceForTest(PieceType type, int x = 3, int y = 0, PowerUpType powerUp = PowerUpType::None, int cellIdx = 1);
};

} // namespace tetris
