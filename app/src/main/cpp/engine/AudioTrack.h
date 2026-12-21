#pragma once

#include <array>
#include <atomic>
#include <cstddef>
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

    std::vector<float> computeWaveformPeaks(size_t numBins) const;

private:
    std::array<std::atomic<float*>, kMaxBlocks> mBlocks{};
    std::atomic<size_t> mTotalFrames{0};
};

struct AudioTrack {
    std::atomic<bool> active{false};
    std::atomic<bool> muted{false};
    std::atomic<bool> solo{false};
    std::atomic<bool> armed{false};
    std::atomic<float> gain{0.85f};
    std::atomic<float> pan{0.0f};
    std::atomic<float> peakMeter{0.0f};

    ChunkedAudioBuffer buffer;
};

} // namespace grand
