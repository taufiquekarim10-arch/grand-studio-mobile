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

std::vector<float> ChunkedAudioBuffer::computePeaksRange(size_t startOffset, size_t length, size_t numBins) const {
    std::vector<float> peaks(numBins, 0.0f);
    size_t total = getTotalFrames();
    if (total == 0 || length == 0 || numBins == 0 || startOffset >= total) return peaks;

    size_t avail = std::min(length, total - startOffset);
    double step = static_cast<double>(avail) / static_cast<double>(numBins);
    for (size_t b = 0; b < numBins; ++b) {
        size_t s = startOffset + static_cast<size_t>(b * step);
        size_t e = startOffset + std::min<size_t>(avail, static_cast<size_t>((b + 1) * step));
        if (e <= s) e = std::min(total, s + 1);

        size_t span = e - s;
        size_t stride = std::max<size_t>(1, span / 24);
        float maxPeak = 0.0f;
        for (size_t i = s; i < e; i += stride) {
            float v = std::abs(readSample(i));
            if (v > maxPeak) maxPeak = v;
        }
        peaks[b] = std::min(1.0f, maxPeak);
    }
    return peaks;
}

size_t AudioTrack::getMaxEndFrame() const {
    size_t maxEnd = 0;
    for (const auto& c : clips) {
        if (c.active.load(std::memory_order_acquire)) {
            maxEnd = std::max(maxEnd, c.startFrame.load() + c.lengthFrames.load());
        }
    }
    return maxEnd;
}

} // namespace grand
