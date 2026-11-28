#pragma once

#include <array>
#include <cstdint>
#include <filesystem>
#include <map>
#include <mutex>
#include <string>
#include <vector>
#include "core/Types.h"

namespace tetris {

// Multi-channel Audio Pool Manager (8 SFX channels + 1 BGM channel)
// Resolves Round 1 Issue #3: prevents Tetris Clear celebration SFX from being cut off
class SoundManager {
public:
    static constexpr size_t NUM_SFX_CHANNELS = 8;

private:
    struct ChannelSlot {
        void* waveOutHandle = nullptr;
        std::vector<uint8_t> activePcmBuffer;
        uint8_t headerStorage[64]{}; // WAVEHDR storage
        bool headerPrepared = false;
        SoundEvent lastEvent = SoundEvent::Move;
        uint64_t startTickMs = 0;
        uint32_t durationMs = 0;
    };

    std::map<SoundEvent, std::vector<int16_t>> sfxSamples_;
    std::vector<int16_t> bgmSamples_;

    std::array<ChannelSlot, NUM_SFX_CHANNELS> sfxChannels_{};
    void* bgmWaveOut_ = nullptr;
    std::vector<uint8_t> bgmPcmBuffer_;
    uint8_t bgmHeaderStorage_[64]{};
    bool bgmPrepared_ = false;
    bool bgmPlaying_ = false;

    size_t nextChannelCursor_ = 0;
    bool initialized_ = false;
    bool audioDeviceAvailable_ = false;
    bool sfxEnabled_ = true;
    bool bgmEnabled_ = true;
    float masterVolume_ = 0.80f;

    // Logical channel tracker (works even on headless CI systems without audio hardware)
    struct LogicalPlayRecord {
        size_t channelIndex = 0;
        SoundEvent event = SoundEvent::Move;
        uint64_t startTickMs = 0;
        uint32_t durationMs = 0;
        bool preempted = false;
    };
    std::array<LogicalPlayRecord, NUM_SFX_CHANNELS> logicalChannels_{};
    std::vector<LogicalPlayRecord> playHistory_;

    void generateOrLoadWavAssets();
    static bool writeWavFile(const std::filesystem::path& path, const std::vector<int16_t>& samples, uint32_t sampleRate = 44100);
    static bool readWavFile(const std::filesystem::path& path, std::vector<int16_t>& outSamples);
    size_t selectAvailableChannel(uint64_t nowMs);

public:
    SoundManager();
    ~SoundManager();

    bool initialize(bool openHardwareDevice = true);
    void shutdown();

    // Returns assigned SFX channel index (0..7)
    size_t playSFX(SoundEvent event);
    void startBGM();
    void stopBGM();
    void updateBGM();

    void setSFXEnabled(bool enabled) { sfxEnabled_ = enabled; }
    void setBGMEnabled(bool enabled);
    void toggleMuteAll();
    void setMasterVolume(float volume);

    bool isSFXEnabled() const { return sfxEnabled_; }
    bool isBGMEnabled() const { return bgmEnabled_; }
    bool isInitialized() const { return initialized_; }
    float getMasterVolume() const { return masterVolume_; }

    // Inspection helpers for automated testing (TC-24 Audio Multi-channeling)
    size_t getActiveLogicalChannelCount(uint64_t nowMs) const;
    bool wasEventPreempted(SoundEvent event) const;
    size_t getLoadedSFXCount() const { return sfxSamples_.size(); }
    void clearPlayHistory() { playHistory_.clear(); }
};

} // namespace tetris
