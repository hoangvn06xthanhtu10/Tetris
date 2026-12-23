#include "managers/SoundManager.h"
#include <windows.h>
#include <mmsystem.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <fstream>
#include "managers/DataPaths.h"

namespace tetris {

namespace {
constexpr uint32_t SAMPLE_RATE = 44100;
constexpr double TWO_PI = 6.28318530717958647692;

struct NoteSeg {
    double freqHz;
    double durationSec;
    double volume;
};

std::vector<int16_t> synthesizeSequence(const std::vector<NoteSeg>& notes, bool squareBlend = true) {
    size_t totalSamples = 0;
    for (const auto& n : notes) {
        totalSamples += static_cast<size_t>(n.durationSec * SAMPLE_RATE);
    }
    std::vector<int16_t> pcm;
    pcm.reserve(totalSamples);

    double phase = 0.0;
    for (const auto& n : notes) {
        const size_t count = static_cast<size_t>(n.durationSec * SAMPLE_RATE);
        const size_t attackSamples = std::min<size_t>(count / 5, 220);
        const size_t releaseSamples = std::min<size_t>(count / 3, 800);

        for (size_t i = 0; i < count; ++i) {
            if (n.freqHz <= 1.0) {
                pcm.push_back(0);
                continue;
            }
            double env = 1.0;
            if (i < attackSamples && attackSamples > 0) {
                env = static_cast<double>(i) / static_cast<double>(attackSamples);
            } else if (i + releaseSamples > count && releaseSamples > 0) {
                env = static_cast<double>(count - i) / static_cast<double>(releaseSamples);
            }
            phase += TWO_PI * n.freqHz / static_cast<double>(SAMPLE_RATE);
            if (phase > TWO_PI) phase -= TWO_PI;

            double s = std::sin(phase);
            if (squareBlend) {
                double sq = (s >= 0.0) ? 0.55 : -0.55;
                s = 0.65 * s + 0.35 * sq;
            }
            double val = s * env * n.volume * 24000.0;
            val = std::clamp(val, -32000.0, 32000.0);
            pcm.push_back(static_cast<int16_t>(val));
        }
    }
    return pcm;
}

std::vector<int16_t> synthesizeSweep(double startHz, double endHz, double durationSec, double volume) {
    const size_t count = static_cast<size_t>(durationSec * SAMPLE_RATE);
    std::vector<int16_t> pcm(count, 0);
    double phase = 0.0;
    for (size_t i = 0; i < count; ++i) {
        double t = static_cast<double>(i) / static_cast<double>(count);
        double freq = startHz + (endHz - startHz) * t;
        double env = 1.0 - t;
        phase += TWO_PI * freq / static_cast<double>(SAMPLE_RATE);
        double s = std::sin(phase) * env * volume * 26000.0;
        pcm[i] = static_cast<int16_t>(std::clamp(s, -32000.0, 32000.0));
    }
    return pcm;
}
} // namespace

SoundManager::SoundManager() {
    static_assert(sizeof(WAVEHDR) <= sizeof(ChannelSlot::headerStorage), "WAVEHDR storage size check");
}

SoundManager::~SoundManager() {
    shutdown();
}

bool SoundManager::writeWavFile(const std::filesystem::path& path, const std::vector<int16_t>& samples, uint32_t sampleRate) {
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    if (!out.is_open()) return false;

    const uint32_t dataBytes = static_cast<uint32_t>(samples.size() * sizeof(int16_t));
    const uint32_t riffSize = 36 + dataBytes;
    const uint16_t audioFormat = 1; // PCM
    const uint16_t numChannels = 1;
    const uint32_t byteRate = sampleRate * numChannels * sizeof(int16_t);
    const uint16_t blockAlign = numChannels * sizeof(int16_t);
    const uint16_t bitsPerSample = 16;
    const uint32_t fmtChunkSize = 16;

    out.write("RIFF", 4);
    out.write(reinterpret_cast<const char*>(&riffSize), 4);
    out.write("WAVE", 4);
    out.write("fmt ", 4);
    out.write(reinterpret_cast<const char*>(&fmtChunkSize), 4);
    out.write(reinterpret_cast<const char*>(&audioFormat), 2);
    out.write(reinterpret_cast<const char*>(&numChannels), 2);
    out.write(reinterpret_cast<const char*>(&sampleRate), 4);
    out.write(reinterpret_cast<const char*>(&byteRate), 4);
    out.write(reinterpret_cast<const char*>(&blockAlign), 2);
    out.write(reinterpret_cast<const char*>(&bitsPerSample), 2);
    out.write("data", 4);
    out.write(reinterpret_cast<const char*>(&dataBytes), 4);
    if (!samples.empty()) {
        out.write(reinterpret_cast<const char*>(samples.data()), dataBytes);
    }
    return true;
}

bool SoundManager::readWavFile(const std::filesystem::path& path, std::vector<int16_t>& outSamples) {
    std::ifstream in(path, std::ios::binary | std::ios::ate);
    if (!in.is_open()) return false;
    const auto fileSize = in.tellg();
    if (fileSize < 12) return false;

    std::vector<uint8_t> bytes(static_cast<size_t>(fileSize));
    in.seekg(0, std::ios::beg);
    if (!in.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()))) return false;
    auto readU16 = [&bytes](size_t pos) -> uint16_t {
        return static_cast<uint16_t>(bytes[pos]) | (static_cast<uint16_t>(bytes[pos + 1]) << 8);
    };
    auto readU32 = [&bytes](size_t pos) -> uint32_t {
        return static_cast<uint32_t>(bytes[pos]) |
            (static_cast<uint32_t>(bytes[pos + 1]) << 8) |
            (static_cast<uint32_t>(bytes[pos + 2]) << 16) |
            (static_cast<uint32_t>(bytes[pos + 3]) << 24);
    };
    if (std::memcmp(bytes.data(), "RIFF", 4) != 0 || std::memcmp(bytes.data() + 8, "WAVE", 4) != 0) return false;

    uint16_t format = 0, channels = 0, bitsPerSample = 0, blockAlign = 0;
    uint32_t sampleRate = 0;
    size_t dataOffset = 0, dataSize = 0;
    for (size_t pos = 12; pos + 8 <= bytes.size();) {
        const uint32_t chunkSize = readU32(pos + 4);
        const size_t chunkData = pos + 8;
        if (chunkSize > bytes.size() - chunkData) return false;
        if (std::memcmp(bytes.data() + pos, "fmt ", 4) == 0 && chunkSize >= 16) {
            format = readU16(chunkData);
            channels = readU16(chunkData + 2);
            sampleRate = readU32(chunkData + 4);
            blockAlign = readU16(chunkData + 12);
            bitsPerSample = readU16(chunkData + 14);
        } else if (std::memcmp(bytes.data() + pos, "data", 4) == 0) {
            dataOffset = chunkData;
            dataSize = chunkSize;
        }
        const size_t next = chunkData + chunkSize + (chunkSize & 1u);
        if (next <= pos) return false;
        pos = next;
    }
    if (format != 1 || channels == 0 || bitsPerSample != 16 || sampleRate == 0 ||
        blockAlign != channels * sizeof(int16_t) || dataOffset == 0 || dataSize < blockAlign) return false;

    const size_t frameCount = dataSize / blockAlign;
    std::vector<int16_t> mono(frameCount);
    for (size_t frame = 0; frame < frameCount; ++frame) {
        int32_t sum = 0;
        const size_t frameOffset = dataOffset + frame * blockAlign;
        for (uint16_t channel = 0; channel < channels; ++channel) {
            const size_t sampleOffset = frameOffset + channel * sizeof(int16_t);
            sum += static_cast<int16_t>(readU16(sampleOffset));
        }
        mono[frame] = static_cast<int16_t>(sum / channels);
    }

    if (sampleRate == SAMPLE_RATE) {
        outSamples = std::move(mono);
        return !outSamples.empty();
    }
    const size_t outputCount = static_cast<size_t>(
        static_cast<double>(mono.size()) * SAMPLE_RATE / sampleRate);
    if (outputCount == 0) return false;
    outSamples.resize(outputCount);
    for (size_t i = 0; i < outputCount; ++i) {
        const double sourcePos = static_cast<double>(i) * sampleRate / SAMPLE_RATE;
        const size_t left = std::min(static_cast<size_t>(sourcePos), mono.size() - 1);
        const size_t right = std::min(left + 1, mono.size() - 1);
        const double fraction = sourcePos - left;
        outSamples[i] = static_cast<int16_t>(mono[left] + (mono[right] - mono[left]) * fraction);
    }
    return true;
}

void SoundManager::generateOrLoadWavAssets() {
    DataPaths::ensureDirectoriesExist();
    const auto audioDir = DataPaths::getAudioDir();

    auto ensureAsset = [&](SoundEvent ev, const char* filename, auto generator) {
        const auto p = audioDir / filename;
        std::vector<int16_t> samples;
        if (!std::filesystem::exists(p) || !readWavFile(p, samples) || samples.empty()) {
            samples = generator();
            writeWavFile(p, samples, SAMPLE_RATE);
        }
        sfxSamples_[ev] = std::move(samples);
    };

    ensureAsset(SoundEvent::Move, "move.wav", [] {
        return synthesizeSequence({{540.0, 0.032, 0.35}}, false);
    });
    ensureAsset(SoundEvent::Rotate, "rotate.wav", [] {
        return synthesizeSequence({{660.0, 0.028, 0.42}, {880.0, 0.035, 0.42}}, true);
    });
    ensureAsset(SoundEvent::SoftDrop, "softdrop.wav", [] {
        return synthesizeSequence({{330.0, 0.020, 0.25}}, false);
    });
    ensureAsset(SoundEvent::HardDrop, "harddrop.wav", [] {
        return synthesizeSweep(420.0, 95.0, 0.095, 0.65);
    });
    ensureAsset(SoundEvent::Lock, "lock.wav", [] {
        return synthesizeSequence({{220.0, 0.045, 0.40}}, false);
    });
    ensureAsset(SoundEvent::Hold, "hold.wav", [] {
        return synthesizeSequence({{587.33, 0.038, 0.45}, {783.99, 0.048, 0.45}}, true);
    });
    ensureAsset(SoundEvent::LineClear, "line_clear.wav", [] {
        return synthesizeSequence({
            {523.25, 0.06, 0.55}, {659.25, 0.06, 0.55}, {783.99, 0.11, 0.60}
        }, true);
    });
    ensureAsset(SoundEvent::TetrisClear, "tetris_clear.wav", [] {
        // Celebratory 560ms 4-line fanfare (must never be interrupted by next piece drop!)
        return synthesizeSequence({
            {523.25, 0.08, 0.70}, {659.25, 0.08, 0.70},
            {783.99, 0.08, 0.75}, {1046.50, 0.32, 0.80}
        }, true);
    });
    ensureAsset(SoundEvent::LevelUp, "level_up.wav", [] {
        return synthesizeSequence({
            {440.0, 0.07, 0.55}, {554.37, 0.07, 0.55},
            {659.25, 0.07, 0.60}, {880.0, 0.16, 0.65}
        }, true);
    });
    ensureAsset(SoundEvent::MenuSelect, "menu_select.wav", [] {
        return synthesizeSequence({{740.0, 0.045, 0.45}}, true);
    });
    ensureAsset(SoundEvent::GameOver, "game_over.wav", [] {
        return synthesizeSequence({
            {440.0, 0.14, 0.60}, {415.30, 0.14, 0.60},
            {392.0, 0.14, 0.60}, {369.99, 0.28, 0.65}
        }, true);
    });

    // Korobeiniki-inspired arcade BGM loop
    const auto bgmPath = audioDir / "bgm_theme.wav";
    if (!std::filesystem::exists(bgmPath) || !readWavFile(bgmPath, bgmSamples_) || bgmSamples_.empty()) {
        const double q = 0.20;
        const double e = 0.10;
        const double h = 0.40;
        bgmSamples_ = synthesizeSequence({
            {659.25, q, 0.20}, {493.88, e, 0.18}, {523.25, e, 0.18}, {587.33, q, 0.20},
            {523.25, e, 0.18}, {493.88, e, 0.18}, {440.00, q, 0.20}, {440.00, e, 0.18},
            {523.25, e, 0.18}, {659.25, q, 0.22}, {587.33, e, 0.18}, {523.25, e, 0.18},
            {493.88, q + e, 0.20}, {523.25, e, 0.18}, {587.33, q, 0.20}, {659.25, q, 0.20},
            {523.25, q, 0.18}, {440.00, q, 0.18}, {440.00, h, 0.18},
            {587.33, q + e, 0.21}, {698.46, e, 0.20}, {880.00, q, 0.22}, {783.99, e, 0.20},
            {698.46, e, 0.20}, {659.25, q + e, 0.20}, {523.25, e, 0.18}, {659.25, q, 0.20},
            {587.33, e, 0.18}, {523.25, e, 0.18}, {493.88, q, 0.18}, {493.88, e, 0.18},
            {523.25, e, 0.18}, {587.33, q, 0.20}, {659.25, q, 0.20}, {523.25, q, 0.18},
            {440.00, q, 0.18}, {440.00, h, 0.18}
        }, true);
        writeWavFile(bgmPath, bgmSamples_, SAMPLE_RATE);
    }
}

bool SoundManager::initialize(bool openHardwareDevice) {
    if (initialized_) return true;
    generateOrLoadWavAssets();

    WAVEFORMATEX wfx{};
    wfx.wFormatTag = WAVE_FORMAT_PCM;
    wfx.nChannels = 1;
    wfx.nSamplesPerSec = SAMPLE_RATE;
    wfx.wBitsPerSample = 16;
    wfx.nBlockAlign = 2;
    wfx.nAvgBytesPerSec = SAMPLE_RATE * 2;

    audioDeviceAvailable_ = false;
    if (openHardwareDevice && waveOutGetNumDevs() > 0) {
        size_t openedCount = 0;
        for (auto& slot : sfxChannels_) {
            HWAVEOUT hOut = nullptr;
            if (waveOutOpen(&hOut, WAVE_MAPPER, &wfx, 0, 0, CALLBACK_NULL) == MMSYSERR_NOERROR) {
                slot.waveOutHandle = hOut;
                ++openedCount;
            }
        }
        HWAVEOUT hBgm = nullptr;
        if (waveOutOpen(&hBgm, WAVE_MAPPER, &wfx, 0, 0, CALLBACK_NULL) == MMSYSERR_NOERROR) {
            bgmWaveOut_ = hBgm;
        }
        audioDeviceAvailable_ = (openedCount > 0);
    }

    initialized_ = true;
    return true;
}

void SoundManager::shutdown() {
    stopBGM();
    if (bgmWaveOut_) {
        waveOutClose(static_cast<HWAVEOUT>(bgmWaveOut_));
        bgmWaveOut_ = nullptr;
    }
    for (auto& slot : sfxChannels_) {
        if (slot.waveOutHandle) {
            HWAVEOUT hOut = static_cast<HWAVEOUT>(slot.waveOutHandle);
            waveOutReset(hOut);
            if (slot.headerPrepared) {
                auto* hdr = reinterpret_cast<WAVEHDR*>(slot.headerStorage);
                waveOutUnprepareHeader(hOut, hdr, sizeof(WAVEHDR));
                slot.headerPrepared = false;
            }
            waveOutClose(hOut);
            slot.waveOutHandle = nullptr;
        }
    }
    initialized_ = false;
}

size_t SoundManager::selectAvailableChannel(uint64_t nowMs) {
    // First pass: choose a free channel whose previous sound has finished playing
    for (size_t offset = 0; offset < NUM_SFX_CHANNELS; ++offset) {
        size_t idx = (nextChannelCursor_ + offset) % NUM_SFX_CHANNELS;
        const auto& logical = logicalChannels_[idx];
        if (logical.durationMs == 0 || nowMs >= logical.startTickMs + logical.durationMs) {
            nextChannelCursor_ = (idx + 1) % NUM_SFX_CHANNELS;
            return idx;
        }
    }
    // Second pass (all 8 channels saturated simultaneously): avoid preempting TetrisClear if possible
    for (size_t offset = 0; offset < NUM_SFX_CHANNELS; ++offset) {
        size_t idx = (nextChannelCursor_ + offset) % NUM_SFX_CHANNELS;
        if (logicalChannels_[idx].event != SoundEvent::TetrisClear) {
            nextChannelCursor_ = (idx + 1) % NUM_SFX_CHANNELS;
            return idx;
        }
    }
    size_t fallback = nextChannelCursor_;
    nextChannelCursor_ = (nextChannelCursor_ + 1) % NUM_SFX_CHANNELS;
    return fallback;
}

size_t SoundManager::playSFX(SoundEvent event) {
    if (!initialized_) {
        initialize(false);
    }
    if (!sfxEnabled_) {
        return 0;
    }
    auto it = sfxSamples_.find(event);
    if (it == sfxSamples_.end() || it->second.empty()) {
        return 0;
    }

    const uint64_t nowMs = GetTickCount64();
    const uint32_t durationMs = std::max<uint32_t>(
        10, static_cast<uint32_t>((it->second.size() * 1000ULL) / SAMPLE_RATE)
    );
    const size_t chIdx = selectAvailableChannel(nowMs);

    // Check if an active sound on chIdx was preempted
    auto& prevLogical = logicalChannels_[chIdx];
    if (prevLogical.durationMs > 0 && nowMs < prevLogical.startTickMs + prevLogical.durationMs) {
        for (auto& rec : playHistory_) {
            if (rec.channelIndex == chIdx && rec.startTickMs == prevLogical.startTickMs) {
                rec.preempted = true;
            }
        }
    }

    LogicalPlayRecord rec{chIdx, event, nowMs, durationMs, false};
    logicalChannels_[chIdx] = rec;
    playHistory_.push_back(rec);

    // Hardware playback on dedicated channel slot
    auto& slot = sfxChannels_[chIdx];
    if (audioDeviceAvailable_ && slot.waveOutHandle) {
        HWAVEOUT hOut = static_cast<HWAVEOUT>(slot.waveOutHandle);
        auto* hdr = reinterpret_cast<WAVEHDR*>(slot.headerStorage);
        waveOutReset(hOut);
        if (slot.headerPrepared) {
            waveOutUnprepareHeader(hOut, hdr, sizeof(WAVEHDR));
            slot.headerPrepared = false;
        }

        const auto& src = it->second;
        slot.activePcmBuffer.resize(src.size() * sizeof(int16_t));
        auto* dstSamples = reinterpret_cast<int16_t*>(slot.activePcmBuffer.data());
        for (size_t i = 0; i < src.size(); ++i) {
            dstSamples[i] = static_cast<int16_t>(src[i] * masterVolume_);
        }

        std::memset(hdr, 0, sizeof(WAVEHDR));
        hdr->lpData = reinterpret_cast<LPSTR>(slot.activePcmBuffer.data());
        hdr->dwBufferLength = static_cast<DWORD>(slot.activePcmBuffer.size());

        if (waveOutPrepareHeader(hOut, hdr, sizeof(WAVEHDR)) == MMSYSERR_NOERROR) {
            slot.headerPrepared = true;
            waveOutWrite(hOut, hdr, sizeof(WAVEHDR));
        }
    }

    return chIdx;
}

void SoundManager::startBGM() {
    if (!initialized_ || !bgmEnabled_ || !audioDeviceAvailable_ || !bgmWaveOut_ || bgmSamples_.empty()) {
        return;
    }
    if (bgmPlaying_) return;

    HWAVEOUT hOut = static_cast<HWAVEOUT>(bgmWaveOut_);
    auto* hdr = reinterpret_cast<WAVEHDR*>(bgmHeaderStorage_);
    waveOutReset(hOut);
    if (bgmPrepared_) {
        waveOutUnprepareHeader(hOut, hdr, sizeof(WAVEHDR));
        bgmPrepared_ = false;
    }

    bgmPcmBuffer_.resize(bgmSamples_.size() * sizeof(int16_t));
    auto* dst = reinterpret_cast<int16_t*>(bgmPcmBuffer_.data());
    for (size_t i = 0; i < bgmSamples_.size(); ++i) {
        dst[i] = static_cast<int16_t>(bgmSamples_[i] * masterVolume_);
    }

    std::memset(hdr, 0, sizeof(WAVEHDR));
    hdr->lpData = reinterpret_cast<LPSTR>(bgmPcmBuffer_.data());
    hdr->dwBufferLength = static_cast<DWORD>(bgmPcmBuffer_.size());
    hdr->dwFlags = WHDR_BEGINLOOP | WHDR_ENDLOOP;
    hdr->dwLoops = 0xFFFF;

    if (waveOutPrepareHeader(hOut, hdr, sizeof(WAVEHDR)) == MMSYSERR_NOERROR) {
        bgmPrepared_ = true;
        waveOutWrite(hOut, hdr, sizeof(WAVEHDR));
        bgmPlaying_ = true;
    }
}

void SoundManager::stopBGM() {
    if (bgmWaveOut_) {
        HWAVEOUT hOut = static_cast<HWAVEOUT>(bgmWaveOut_);
        waveOutReset(hOut);
        if (bgmPrepared_) {
            auto* hdr = reinterpret_cast<WAVEHDR*>(bgmHeaderStorage_);
            waveOutUnprepareHeader(hOut, hdr, sizeof(WAVEHDR));
            bgmPrepared_ = false;
        }
    }
    bgmPlaying_ = false;
}

void SoundManager::updateBGM() {
    if (bgmEnabled_ && !bgmPlaying_) {
        startBGM();
    } else if (!bgmEnabled_ && bgmPlaying_) {
        stopBGM();
    }
}

void SoundManager::setBGMEnabled(bool enabled) {
    bgmEnabled_ = enabled;
    if (!bgmEnabled_) {
        stopBGM();
    }
}

void SoundManager::toggleMuteAll() {
    bool newState = !(sfxEnabled_ || bgmEnabled_);
    sfxEnabled_ = newState;
    setBGMEnabled(newState);
}

void SoundManager::setMasterVolume(float volume) {
    masterVolume_ = std::clamp(volume, 0.0f, 1.0f);
}

size_t SoundManager::getActiveLogicalChannelCount(uint64_t nowMs) const {
    size_t active = 0;
    for (const auto& c : logicalChannels_) {
        if (c.durationMs > 0 && nowMs < c.startTickMs + c.durationMs) {
            ++active;
        }
    }
    return active;
}

bool SoundManager::wasEventPreempted(SoundEvent event) const {
    for (const auto& rec : playHistory_) {
        if (rec.event == event && rec.preempted) {
            return true;
        }
    }
    return false;
}

} // namespace tetris
