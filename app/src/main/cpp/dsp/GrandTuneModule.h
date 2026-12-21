#pragma once

#include "AudioEffect.h"
#include <array>
#include <atomic>
#include <vector>

namespace grand {

class GrandTuneModule : public AudioEffect {
public:
    GrandTuneModule();

    void prepare(int sampleRate) override;
    void process(float* monoBuffer, size_t numFrames) override;
    void setEnabled(bool enabled) override;
    bool isEnabled() const override { return mEnabled.load(std::memory_order_relaxed); }

    // 0 = Auto Key/Scale, 1 = Manual
    void setAutoKeyMode(bool autoMode) { mAutoKeyMode.store(autoMode, std::memory_order_relaxed); }
    void setManualKey(int key) { mManualKey.store((key % 12 + 12) % 12, std::memory_order_relaxed); }
    // 0 = Major, 1 = Minor, 2 = Chromatic, 3 = Pentatonic
    void setManualScale(int scale) { mManualScale.store(scale, std::memory_order_relaxed); }
    void setRetuneSpeed(float speed01) { mRetuneSpeed.store(speed01, std::memory_order_relaxed); }
    void setHumanize(float humanize01) { mHumanize.store(humanize01, std::memory_order_relaxed); }

    float getDetectedPitchHz() const { return mDetectedHz.load(std::memory_order_relaxed); }
    int getDetectedMidiNote() const { return mDetectedMidi.load(std::memory_order_relaxed); }
    int getTargetMidiNote() const { return mTargetMidi.load(std::memory_order_relaxed); }
    float getCentsDeviation() const { return mCentsDev.load(std::memory_order_relaxed); }
    int getActiveKey() const { return mActiveKey.load(std::memory_order_relaxed); }
    int getActiveScale() const { return mActiveScale.load(std::memory_order_relaxed); }

private:
    static constexpr size_t kYinWindow = 1536;
    static constexpr size_t kDelayRingSize = 8192;

    std::atomic<bool> mEnabled{false};
    std::atomic<bool> mAutoKeyMode{true};
    std::atomic<int> mManualKey{0};
    std::atomic<int> mManualScale{0};
    std::atomic<float> mRetuneSpeed{0.75f};
    std::atomic<float> mHumanize{0.25f};
    std::atomic<int> mSampleRate{48000};

    std::atomic<float> mDetectedHz{0.0f};
    std::atomic<int> mDetectedMidi{-1};
    std::atomic<int> mTargetMidi{-1};
    std::atomic<float> mCentsDev{0.0f};
    std::atomic<int> mActiveKey{0};
    std::atomic<int> mActiveScale{0};

    std::vector<float> mYinBuf;
    size_t mYinWrite{0};
    size_t mHopCounter{0};

    std::array<float, 12> mPitchHist{};
    int mVoicedFrames{0};

    std::vector<float> mShiftRing;
    size_t mRingWrite{0};
    float mPhase{0.0f};
    float mCurrentRatio{1.0f};
    float mTargetRatio{1.0f};
    float mPeriodSamples{240.0f};
    float mWetMix{0.0f};

    float estimatePitchFastYin(int sampleRate) const;
    void updateKeyDetection(int midiNote);
    int snapMidiToScale(float midiFloat, int key, int scale) const;
};

} // namespace grand
