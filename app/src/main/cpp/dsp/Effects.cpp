#include "Effects.h"
#include <algorithm>
#include <cmath>

namespace grand {

static constexpr float kPi = 3.14159265358979323846f;

static inline float dbToLin(float db) {
    return std::pow(10.0f, db * 0.05f);
}

static inline float linToDb(float lin) {
    return 20.0f * std::log10(std::max(lin, 1e-6f));
}

float BiquadFilter::processSample(float x) {
    float y = b0 * x + z1;
    z1 = b1 * x - a1 * y + z2;
    z2 = b2 * x - a2 * y;
    return y;
}

void BiquadFilter::setLowShelf(float sr, float freq, float gainDb) {
    float A = std::pow(10.0f, gainDb / 40.0f);
    float w0 = 2.0f * kPi * freq / sr;
    float cosw = std::cos(w0);
    float sinw = std::sin(w0);
    float alpha = sinw / 2.0f * std::sqrt(2.0f);
    float sqA = 2.0f * std::sqrt(A) * alpha;

    float a0 = (A + 1.0f) + (A - 1.0f) * cosw + sqA;
    b0 = (A * ((A + 1.0f) - (A - 1.0f) * cosw + sqA)) / a0;
    b1 = (2.0f * A * ((A - 1.0f) - (A + 1.0f) * cosw)) / a0;
    b2 = (A * ((A + 1.0f) - (A - 1.0f) * cosw - sqA)) / a0;
    a1 = (-2.0f * ((A - 1.0f) + (A + 1.0f) * cosw)) / a0;
    a2 = ((A + 1.0f) + (A - 1.0f) * cosw - sqA) / a0;
}

void BiquadFilter::setHighShelf(float sr, float freq, float gainDb) {
    float A = std::pow(10.0f, gainDb / 40.0f);
    float w0 = 2.0f * kPi * freq / sr;
    float cosw = std::cos(w0);
    float sinw = std::sin(w0);
    float alpha = sinw / 2.0f * std::sqrt(2.0f);
    float sqA = 2.0f * std::sqrt(A) * alpha;

    float a0 = (A + 1.0f) - (A - 1.0f) * cosw + sqA;
    b0 = (A * ((A + 1.0f) + (A - 1.0f) * cosw + sqA)) / a0;
    b1 = (-2.0f * A * ((A - 1.0f) + (A + 1.0f) * cosw)) / a0;
    b2 = (A * ((A + 1.0f) + (A - 1.0f) * cosw - sqA)) / a0;
    a1 = (2.0f * ((A - 1.0f) - (A + 1.0f) * cosw)) / a0;
    a2 = ((A + 1.0f) - (A - 1.0f) * cosw - sqA) / a0;
}

void BiquadFilter::setPeaking(float sr, float freq, float q, float gainDb) {
    float A = std::pow(10.0f, gainDb / 40.0f);
    float w0 = 2.0f * kPi * freq / sr;
    float cosw = std::cos(w0);
    float alpha = std::sin(w0) / (2.0f * q);

    float a0 = 1.0f + alpha / A;
    b0 = (1.0f + alpha * A) / a0;
    b1 = (-2.0f * cosw) / a0;
    b2 = (1.0f - alpha * A) / a0;
    a1 = (-2.0f * cosw) / a0;
    a2 = (1.0f - alpha / A) / a0;
}

void BiquadFilter::setHighPass(float sr, float freq, float q) {
    float w0 = 2.0f * kPi * freq / sr;
    float cosw = std::cos(w0);
    float alpha = std::sin(w0) / (2.0f * q);
    float a0 = 1.0f + alpha;
    b0 = ((1.0f + cosw) * 0.5f) / a0;
    b1 = (-(1.0f + cosw)) / a0;
    b2 = ((1.0f + cosw) * 0.5f) / a0;
    a1 = (-2.0f * cosw) / a0;
    a2 = (1.0f - alpha) / a0;
}

void ThreeBandEq::prepare(int sampleRate) {
    mSampleRate.store(sampleRate > 0 ? sampleRate : 48000, std::memory_order_relaxed);
    mLow.reset(); mMid.reset(); mHigh.reset();
    mDirty.store(true, std::memory_order_relaxed);
}

void ThreeBandEq::setGains(float lowDb, float midDb, float highDb) {
    mLowDb.store(std::clamp(lowDb, -12.0f, 12.0f), std::memory_order_relaxed);
    mMidDb.store(std::clamp(midDb, -12.0f, 12.0f), std::memory_order_relaxed);
    mHighDb.store(std::clamp(highDb, -12.0f, 12.0f), std::memory_order_relaxed);
    mDirty.store(true, std::memory_order_relaxed);
}

void ThreeBandEq::updateCoeffs() {
    float sr = static_cast<float>(mSampleRate.load(std::memory_order_relaxed));
    mLow.setLowShelf(sr, 110.0f, mLowDb.load(std::memory_order_relaxed));
    mMid.setPeaking(sr, 1200.0f, 0.9f, mMidDb.load(std::memory_order_relaxed));
    mHigh.setHighShelf(sr, 7500.0f, mHighDb.load(std::memory_order_relaxed));
}

void ThreeBandEq::process(float* monoBuffer, size_t numFrames) {
    if (!mEnabled.load(std::memory_order_relaxed)) return;
    if (mDirty.exchange(false, std::memory_order_relaxed)) {
        updateCoeffs();
    }
    for (size_t i = 0; i < numFrames; ++i) {
        float x = monoBuffer[i];
        x = mLow.processSample(x);
        x = mMid.processSample(x);
        x = mHigh.processSample(x);
        monoBuffer[i] = x;
    }
}

void CompressorEffect::prepare(int sampleRate) {
    mSampleRate.store(sampleRate > 0 ? sampleRate : 48000, std::memory_order_relaxed);
    mEnv = 0.0f;
}

void CompressorEffect::setParams(float thresholdDb, float ratio, float makeupDb) {
    mThreshDb.store(std::clamp(thresholdDb, -42.0f, 0.0f), std::memory_order_relaxed);
    mRatio.store(std::clamp(ratio, 1.0f, 16.0f), std::memory_order_relaxed);
    mMakeupDb.store(std::clamp(makeupDb, 0.0f, 18.0f), std::memory_order_relaxed);
}

void CompressorEffect::process(float* monoBuffer, size_t numFrames) {
    if (!mEnabled.load(std::memory_order_relaxed)) return;
    const float sr = static_cast<float>(mSampleRate.load(std::memory_order_relaxed));
    const float att = std::exp(-1.0f / (0.005f * sr));
    const float rel = std::exp(-1.0f / (0.080f * sr));
    const float thresh = mThreshDb.load(std::memory_order_relaxed);
    const float ratio = mRatio.load(std::memory_order_relaxed);
    const float makeup = dbToLin(mMakeupDb.load(std::memory_order_relaxed));

    for (size_t i = 0; i < numFrames; ++i) {
        float x = monoBuffer[i];
        float absX = std::abs(x);
        mEnv = (absX > mEnv) ? (att * mEnv + (1.0f - att) * absX)
                             : (rel * mEnv + (1.0f - rel) * absX);
        float envDb = linToDb(mEnv);
        float grDb = 0.0f;
        if (envDb > thresh) {
            grDb = (envDb - thresh) * (1.0f - 1.0f / ratio);
        }
        monoBuffer[i] = x * dbToLin(-grDb) * makeup;
    }
}

void NoiseReducerEffect::prepare(int sampleRate) {
    int sr = sampleRate > 0 ? sampleRate : 48000;
    mSampleRate.store(sr, std::memory_order_relaxed);
    mHpf.reset();
    mHpf.setHighPass(static_cast<float>(sr), 85.0f, 0.707f);
    mEnv = 0.0f;
    mGateGain = 1.0f;
}

void NoiseReducerEffect::setParams(float thresholdDb, float reductionAmount) {
    mThreshDb.store(std::clamp(thresholdDb, -70.0f, -15.0f), std::memory_order_relaxed);
    mReduction.store(std::clamp(reductionAmount, 0.0f, 1.0f), std::memory_order_relaxed);
}

void NoiseReducerEffect::process(float* monoBuffer, size_t numFrames) {
    if (!mEnabled.load(std::memory_order_relaxed)) return;
    const float sr = static_cast<float>(mSampleRate.load(std::memory_order_relaxed));
    const float att = std::exp(-1.0f / (0.004f * sr));
    const float rel = std::exp(-1.0f / (0.090f * sr));
    const float thresh = mThreshDb.load(std::memory_order_relaxed);
    const float floorGain = 1.0f - mReduction.load(std::memory_order_relaxed) * 0.92f;

    for (size_t i = 0; i < numFrames; ++i) {
        float x = mHpf.processSample(monoBuffer[i]);
        float absX = std::abs(x);
        mEnv = (absX > mEnv) ? (att * mEnv + (1.0f - att) * absX)
                             : (rel * mEnv + (1.0f - rel) * absX);
        float envDb = linToDb(mEnv);
        float targetGain = (envDb >= thresh) ? 1.0f : floorGain;
        float smooth = (targetGain > mGateGain) ? 0.04f : 0.005f;
        mGateGain += (targetGain - mGateGain) * smooth;
        monoBuffer[i] = x * mGateGain;
    }
}

void LimiterEffect::prepare(int sampleRate) {
    mSampleRate.store(sampleRate > 0 ? sampleRate : 48000, std::memory_order_relaxed);
    mGainEnv = 1.0f;
    mLastGrDb.store(0.0f, std::memory_order_relaxed);
}

void LimiterEffect::setParams(float driveDb, float ceilingDb) {
    mDriveDb.store(std::clamp(driveDb, -6.0f, 12.0f), std::memory_order_relaxed);
    mCeilingDb.store(std::clamp(ceilingDb, -6.0f, -0.1f), std::memory_order_relaxed);
}

void LimiterEffect::processStereo(float* interleavedStereo, size_t numFrames) {
    const float drive = dbToLin(mDriveDb.load(std::memory_order_relaxed));
    const bool active = mEnabled.load(std::memory_order_relaxed);
    const float ceiling = dbToLin(mCeilingDb.load(std::memory_order_relaxed));
    const float sr = static_cast<float>(mSampleRate.load(std::memory_order_relaxed));
    const float rel = std::exp(-1.0f / (0.060f * sr));
    float maxGr = 0.0f;

    for (size_t i = 0; i < numFrames; ++i) {
        float l = interleavedStereo[i * 2] * drive;
        float r = interleavedStereo[i * 2 + 1] * drive;
        if (active) {
            float peak = std::max(std::abs(l), std::abs(r));
            float targetGain = (peak > ceiling) ? (ceiling / peak) : 1.0f;
            if (targetGain < mGainEnv) {
                mGainEnv = targetGain;
            } else {
                mGainEnv = rel * mGainEnv + (1.0f - rel) * targetGain;
            }
            l = std::clamp(l * mGainEnv, -ceiling, ceiling);
            r = std::clamp(r * mGainEnv, -ceiling, ceiling);
            float gr = -linToDb(mGainEnv);
            if (gr > maxGr) maxGr = gr;
        }
        interleavedStereo[i * 2] = l;
        interleavedStereo[i * 2 + 1] = r;
    }
    mLastGrDb.store(active ? maxGr : 0.0f, std::memory_order_relaxed);
}

float StereoReverbEffect::Comb::process(float input, float fb, float damp) {
    if (buf.empty()) return 0.0f;
    float out = buf[idx];
    store = out * (1.0f - damp) + store * damp;
    buf[idx] = input + store * fb;
    if (++idx >= buf.size()) idx = 0;
    return out;
}

float StereoReverbEffect::AllPass::process(float input) {
    if (buf.empty()) return input;
    float bufOut = buf[idx];
    float out = -input + bufOut;
    buf[idx] = input + bufOut * 0.5f;
    if (++idx >= buf.size()) idx = 0;
    return out;
}

void StereoReverbEffect::prepare(int sampleRate) {
    float scale = static_cast<float>(sampleRate > 0 ? sampleRate : 48000) / 44100.0f;
    constexpr int cL[4] = {1116, 1188, 1277, 1356};
    constexpr int cR[4] = {1139, 1211, 1300, 1379};
    constexpr int aL[2] = {556, 441};
    constexpr int aR[2] = {579, 464};
    for (int i = 0; i < 4; ++i) {
        mCombL[i].init(static_cast<size_t>(cL[i] * scale));
        mCombR[i].init(static_cast<size_t>(cR[i] * scale));
    }
    for (int i = 0; i < 2; ++i) {
        mApL[i].init(static_cast<size_t>(aL[i] * scale));
        mApR[i].init(static_cast<size_t>(aR[i] * scale));
    }
}

void StereoReverbEffect::setParams(float roomSize, float damping, float wetLevel) {
    mRoomSize.store(std::clamp(roomSize, 0.1f, 0.95f), std::memory_order_relaxed);
    mDamping.store(std::clamp(damping, 0.05f, 0.9f), std::memory_order_relaxed);
    mWet.store(std::clamp(wetLevel, 0.0f, 1.5f), std::memory_order_relaxed);
}

void StereoReverbEffect::processStereo(float* left, float* right, size_t numFrames) {
    const float fb = 0.70f + mRoomSize.load(std::memory_order_relaxed) * 0.25f;
    const float damp = mDamping.load(std::memory_order_relaxed) * 0.6f;
    const float wet = mWet.load(std::memory_order_relaxed) * 0.35f;

    for (size_t i = 0; i < numFrames; ++i) {
        float monoIn = (left[i] + right[i]) * 0.5f;
        float outL = 0.0f, outR = 0.0f;
        for (int c = 0; c < 4; ++c) {
            outL += mCombL[c].process(monoIn, fb, damp);
            outR += mCombR[c].process(monoIn, fb, damp);
        }
        for (int a = 0; a < 2; ++a) {
            outL = mApL[a].process(outL);
            outR = mApR[a].process(outR);
        }
        left[i] = outL * wet;
        right[i] = outR * wet;
    }
}

void StereoDelayEffect::prepare(int sampleRate) {
    mSampleRate.store(sampleRate > 0 ? sampleRate : 48000, std::memory_order_relaxed);
    mBufL.assign(kMaxDelaySamples, 0.0f);
    mBufR.assign(kMaxDelaySamples, 0.0f);
    mWriteIdx = 0;
}

void StereoDelayEffect::setParams(float timeMs, float feedback, float wetLevel) {
    mTimeMs.store(std::clamp(timeMs, 40.0f, 1200.0f), std::memory_order_relaxed);
    mFeedback.store(std::clamp(feedback, 0.0f, 0.85f), std::memory_order_relaxed);
    mWet.store(std::clamp(wetLevel, 0.0f, 1.5f), std::memory_order_relaxed);
}

void StereoDelayEffect::processStereo(float* left, float* right, size_t numFrames) {
    if (mBufL.empty()) return;
    int sr = mSampleRate.load(std::memory_order_relaxed);
    size_t delaySamplesL = std::clamp<size_t>(
        static_cast<size_t>((mTimeMs.load(std::memory_order_relaxed) * 0.001f) * sr),
        1, kMaxDelaySamples - 1
    );
    size_t delaySamplesR = std::clamp<size_t>(
        static_cast<size_t>(delaySamplesL * 0.75f),
        1, kMaxDelaySamples - 1
    );
    float fb = mFeedback.load(std::memory_order_relaxed);
    float wet = mWet.load(std::memory_order_relaxed);

    for (size_t i = 0; i < numFrames; ++i) {
        size_t rIdxL = (mWriteIdx + kMaxDelaySamples - delaySamplesL) % kMaxDelaySamples;
        size_t rIdxR = (mWriteIdx + kMaxDelaySamples - delaySamplesR) % kMaxDelaySamples;
        float tapL = mBufL[rIdxL];
        float tapR = mBufR[rIdxR];

        // Cross-feedback ping-pong flavor
        mBufL[mWriteIdx] = left[i] + tapR * fb;
        mBufR[mWriteIdx] = right[i] + tapL * fb;
        if (++mWriteIdx >= kMaxDelaySamples) mWriteIdx = 0;

        left[i] = tapL * wet;
        right[i] = tapR * wet;
    }
}

} // namespace grand
