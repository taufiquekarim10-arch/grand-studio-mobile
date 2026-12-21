#include "AudioTrack.h"
#include <algorithm>
#include <cmath>

namespace grand {

ChunkedAudioBuffer::~ChunkedAudioBuffer() {
    clear();
}

float ChunkedAudioBuffer::readSample(size_t index) const {
    size_t total = mTotalFrames.load(std::memory_order_acquire);
    if (index >= total) return 0.0f;

    size_t blockIdx = index / kBlockSize;
    if (blockIdx >= kMaxBlocks) return 0.0f;

    float* block = mBlocks[blockIdx].load(std::memory_order_acquire);
    if (!block) return 0.0f;
    return block[index % kBlockSize];
}

void ChunkedAudioBuffer::writeSample(size_t index, float sample) {
    size_t blockIdx = index / kBlockSize;
    if (blockIdx >= kMaxBlocks) return;

    // Ensure blocks up to blockIdx exist
    for (size_t i = 0; i <= blockIdx; ++i) {
        if (mBlocks[i].load(std::memory_order_relaxed) == nullptr) {
            float* newBlock = new float[kBlockSize]();
            mBlocks[i].store(newBlock, std::memory_order_release);
        }
    }

    float* target = mBlocks[blockIdx].load(std::memory_order_relaxed);
    target[index % kBlockSize] = sample;

    size_t prevTotal = mTotalFrames.load(std::memory_order_relaxed);
    if (index + 1 > prevTotal) {
        mTotalFrames.store(index + 1, std::memory_order_release);
    }
}

void ChunkedAudioBuffer::clear() {
    mTotalFrames.store(0, std::memory_order_release);
    for (auto& slot : mBlocks) {
        float* ptr = slot.exchange(nullptr, std::memory_order_acq_rel);
        delete[] ptr;
    }
}

std::vector<float> ChunkedAudioBuffer::computeWaveformPeaks(size_t numBins) const {
    std::vector<float> peaks(numBins, 0.0f);
    size_t total = getTotalFrames();
    if (total == 0 || numBins == 0) return peaks;

    double step = static_cast<double>(total) / static_cast<double>(numBins);
    for (size_t b = 0; b < numBins; ++b) {
        size_t start = static_cast<size_t>(b * step);
        size_t end = std::min<size_t>(total, static_cast<size_t>((b + 1) * step));
        if (end <= start) end = std::min(total, start + 1);

        // Stride inside large bins so UI stays 60fps
        size_t span = end - start;
        size_t stride = std::max<size_t>(1, span / 32);
        float maxPeak = 0.0f;
        for (size_t i = start; i < end; i += stride) {
            float v = std::abs(readSample(i));
            if (v > maxPeak) maxPeak = v;
        }
        peaks[b] = std::min(1.0f, maxPeak);
    }
    return peaks;
}

} // namespace grand
