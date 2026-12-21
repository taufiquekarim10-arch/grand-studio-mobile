#pragma once

#include "AudioEffect.h"
#include "../engine/SpscRingBuffer.h"
#include <atomic>
#include <vector>

namespace grand {

class GrandTuneModule : public AudioEffect {
public:
    GrandTuneModule();

    void prepare(int sampleRate) override;
    void process(float* monoBuffer, size_t numFrames) override;
    void setEnabled(bool enabled) override;
    bool isEnabled() const override;

    void feedAnalysis(const float* monoBuffer, size_t numFrames);
    void updatePitchAnalysis();

    float getDetectedPitchHz() const { return mDetectedHz.load(std::memory_order_relaxed); }
    int getDetectedMidiNote() const { return mDetectedMidi.load(std::memory_order_relaxed); }
    float getCentsDeviation() const { return mCentsDev.load(std::memory_order_relaxed); }

private:
    static constexpr size_t kAnalysisWindow = 2048;

    std::atomic<bool> mEnabled{true};
    std::atomic<int> mSampleRate{48000};
    std::atomic<float> mDetectedHz{0.0f};
    std::atomic<int> mDetectedMidi{-1};
    std::atomic<float> mCentsDev{0.0f};

    SpscRingBuffer<float, 16384> mRing;
    std::vector<float> mWindow;
    size_t mWritePos{0};

    float estimatePitchYin(const float* buffer, size_t size, int sampleRate) const;
};

} // namespace grand
