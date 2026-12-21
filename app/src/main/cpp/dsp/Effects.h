#pragma once

#include "AudioEffect.h"
#include <array>
#include <atomic>
#include <vector>

namespace grand {

struct BiquadFilter {
    float b0{1.0f}, b1{0.0f}, b2{0.0f}, a1{0.0f}, a2{0.0f};
    float z1{0.0f}, z2{0.0f};

    void reset() { z1 = 0.0f; z2 = 0.0f; }
    float processSample(float x);
    void setLowShelf(float sr, float freq, float gainDb);
    void setHighShelf(float sr, float freq, float gainDb);
    void setPeaking(float sr, float freq, float q, float gainDb);
    void setHighPass(float sr, float freq, float q);
};

class ThreeBandEq : public AudioEffect {
public:
    void prepare(int sampleRate) override;
    void process(float* monoBuffer, size_t numFrames) override;
    void setEnabled(bool enabled) override { mEnabled.store(enabled, std::memory_order_relaxed); }
    bool isEnabled() const override { return mEnabled.load(std::memory_order_relaxed); }

    void setGains(float lowDb, float midDb, float highDb);

private:
    std::atomic<bool> mEnabled{false};
    std::atomic<int> mSampleRate{48000};
    std::atomic<float> mLowDb{0.0f}, mMidDb{0.0f}, mHighDb{0.0f};
    std::atomic<bool> mDirty{true};
    BiquadFilter mLow, mMid, mHigh;
    void updateCoeffs();
};

class CompressorEffect : public AudioEffect {
public:
    void prepare(int sampleRate) override;
    void process(float* monoBuffer, size_t numFrames) override;
    void setEnabled(bool enabled) override { mEnabled.store(enabled, std::memory_order_relaxed); }
    bool isEnabled() const override { return mEnabled.load(std::memory_order_relaxed); }

    void setParams(float thresholdDb, float ratio, float makeupDb);

private:
    std::atomic<bool> mEnabled{false};
    std::atomic<int> mSampleRate{48000};
    std::atomic<float> mThreshDb{-18.0f}, mRatio{4.0f}, mMakeupDb{2.0f};
    float mEnv{0.0f};
};

class NoiseReducerEffect : public AudioEffect {
public:
    void prepare(int sampleRate) override;
    void process(float* monoBuffer, size_t numFrames) override;
    void setEnabled(bool enabled) override { mEnabled.store(enabled, std::memory_order_relaxed); }
    bool isEnabled() const override { return mEnabled.load(std::memory_order_relaxed); }

    void setParams(float thresholdDb, float reductionAmount);

private:
    std::atomic<bool> mEnabled{false};
    std::atomic<int> mSampleRate{48000};
    std::atomic<float> mThreshDb{-46.0f}, mReduction{0.75f};
    BiquadFilter mHpf;
    float mEnv{0.0f};
    float mGateGain{1.0f};
};

class LimiterEffect {
public:
    void prepare(int sampleRate);
    void setEnabled(bool enabled) { mEnabled.store(enabled, std::memory_order_relaxed); }
    bool isEnabled() const { return mEnabled.load(std::memory_order_relaxed); }
    void setParams(float driveDb, float ceilingDb);
    void processStereo(float* interleavedStereo, size_t numFrames);
    float getGainReductionDb() const { return mLastGrDb.load(std::memory_order_relaxed); }

private:
    std::atomic<bool> mEnabled{true};
    std::atomic<int> mSampleRate{48000};
    std::atomic<float> mDriveDb{0.0f}, mCeilingDb{-0.5f};
    std::atomic<float> mLastGrDb{0.0f};
    float mGainEnv{1.0f};
};

class StereoReverbEffect {
public:
    void prepare(int sampleRate);
    void setParams(float roomSize, float damping, float wetLevel);
    void processStereo(float* left, float* right, size_t numFrames);

private:
    struct Comb {
        std::vector<float> buf;
        size_t idx{0};
        float store{0.0f};
        void init(size_t size) { buf.assign(size, 0.0f); idx = 0; store = 0.0f; }
        float process(float input, float fb, float damp);
    };
    struct AllPass {
        std::vector<float> buf;
        size_t idx{0};
        void init(size_t size) { buf.assign(size, 0.0f); idx = 0; }
        float process(float input);
    };

    std::atomic<float> mRoomSize{0.65f}, mDamping{0.45f}, mWet{0.8f};
    std::array<Comb, 4> mCombL, mCombR;
    std::array<AllPass, 2> mApL, mApR;
};

class StereoDelayEffect {
public:
    void prepare(int sampleRate);
    void setParams(float timeMs, float feedback, float wetLevel);
    void processStereo(float* left, float* right, size_t numFrames);

private:
    static constexpr size_t kMaxDelaySamples = 96000;
    std::atomic<int> mSampleRate{48000};
    std::atomic<float> mTimeMs{320.0f}, mFeedback{0.38f}, mWet{0.8f};
    std::vector<float> mBufL, mBufR;
    size_t mWriteIdx{0};
};

} // namespace grand
