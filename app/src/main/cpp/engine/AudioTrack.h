#pragma once

#include "../dsp/Effects.h"
#include "../dsp/GrandTuneModule.h"
#include <array>
#include <atomic>
#include <cstddef>
#include <string>
#include <vector>

namespace grand {

class ChunkedAudioBuffer {
public:
    static constexpr size_t kBlockSize = 48000;
    static constexpr size_t kMaxBlocks = 1800;

    ChunkedAudioBuffer() = default;
    ~ChunkedAudioBuffer();

    ChunkedAudioBuffer(const ChunkedAudioBuffer&) = delete;
    ChunkedAudioBuffer& operator=(const ChunkedAudioBuffer&) = delete;

    float readSample(size_t index) const;
    size_t getTotalFrames() const { return mTotalFrames.load(std::memory_order_acquire); }

    void writeSample(size_t index, float sample);
    void clear();

    std::vector<float> computePeaksRange(size_t startOffset, size_t length, size_t numBins) const;

private:
    std::array<std::atomic<float*>, kMaxBlocks> mBlocks{};
    std::atomic<size_t> mTotalFrames{0};
};

struct AudioClipSlot {
    std::atomic<bool> active{false};
    std::atomic<size_t> startFrame{0};
    std::atomic<size_t> trimStartFrame{0};
    std::atomic<size_t> lengthFrames{0};
    std::atomic<ChunkedAudioBuffer*> source{nullptr};
    std::string name;
};

struct AudioTrack {
    static constexpr int kMaxClips = 32;

    std::atomic<bool> active{false};
    std::atomic<bool> muted{false};
    std::atomic<bool> solo{false};
    std::atomic<bool> armed{false};
    std::atomic<float> gain{0.85f};
    std::atomic<float> pan{0.0f};
    // 0 = Master, 1 = Vocal Bus, 2 = Beat Bus
    std::atomic<int> routeBus{0};
    std::atomic<float> sendReverb{0.0f};
    std::atomic<float> sendDelay{0.0f};
    std::atomic<float> peakMeter{0.0f};

    std::array<AudioClipSlot, kMaxClips> clips;

    // Per-Track Insert FX Chain
    NoiseReducerEffect noiseReducer;
    GrandTuneModule grandTune;
    ThreeBandEq eq;
    CompressorEffect compressor;

    void prepareEffects(int sampleRate) {
        noiseReducer.prepare(sampleRate);
        grandTune.prepare(sampleRate);
        eq.prepare(sampleRate);
        compressor.prepare(sampleRate);
    }

    size_t getMaxEndFrame() const;
};

} // namespace grand
