#include "GrandTuneModule.h"
#include <algorithm>
#include <cmath>

namespace grand {

static constexpr float kTwoPi = 6.28318530717958647692f;

GrandTuneModule::GrandTuneModule()
    : mYinBuf(kYinWindow, 0.0f),
      mShiftRing(kDelayRingSize, 0.0f) {}

void GrandTuneModule::prepare(int sampleRate) {
    mSampleRate.store(sampleRate > 0 ? sampleRate : 48000, std::memory_order_relaxed);
    std::fill(mYinBuf.begin(), mYinBuf.end(), 0.0f);
    std::fill(mShiftRing.begin(), mShiftRing.end(), 0.0f);
    mPitchHist.fill(0.0f);
    mYinWrite = 0;
    mHopCounter = 0;
    mVoicedFrames = 0;
    mRingWrite = 0;
    mPhase = 0.0f;
    mCurrentRatio = 1.0f;
    mTargetRatio = 1.0f;
    mWetMix = 0.0f;
}

void GrandTuneModule::setEnabled(bool enabled) {
    mEnabled.store(enabled, std::memory_order_relaxed);
    if (!enabled) {
        mDetectedHz.store(0.0f, std::memory_order_relaxed);
        mDetectedMidi.store(-1, std::memory_order_relaxed);
        mTargetMidi.store(-1, std::memory_order_relaxed);
        mCentsDev.store(0.0f, std::memory_order_relaxed);
    }
}

void GrandTuneModule::process(float* monoBuffer, size_t numFrames) {
    if (!mEnabled.load(std::memory_order_relaxed)) return;
    const int sr = mSampleRate.load(std::memory_order_relaxed);

    const bool autoMode = mAutoKeyMode.load(std::memory_order_relaxed);
    const int key = autoMode ? mActiveKey.load(std::memory_order_relaxed)
                             : mManualKey.load(std::memory_order_relaxed);
    const int scale = autoMode ? mActiveScale.load(std::memory_order_relaxed)
                               : mManualScale.load(std::memory_order_relaxed);
    if (!autoMode) {
        mActiveKey.store(key, std::memory_order_relaxed);
        mActiveScale.store(scale, std::memory_order_relaxed);
    }

    const float speed = std::clamp(mRetuneSpeed.load(std::memory_order_relaxed), 0.0f, 1.0f);
    const float humanize = std::clamp(mHumanize.load(std::memory_order_relaxed), 0.0f, 1.0f);
    // Slew per sample: speed=1 -> instant (~2ms), speed=0 -> slow (~180ms)
    const float slewTauSec = 0.002f + (1.0f - speed) * (1.0f - speed) * 0.178f;
    const float slewAlpha = 1.0f - std::exp(-1.0f / (slewTauSec * sr));

    for (size_t i = 0; i < numFrames; ++i) {
        const float x = monoBuffer[i];

        // Feed YIN analysis ring
        mYinBuf[mYinWrite] = x;
        mYinWrite = (mYinWrite + 1) % kYinWindow;

        if (++mHopCounter >= 256) {
            mHopCounter = 0;
            float hz = estimatePitchFastYin(sr);
            if (hz >= 75.0f && hz <= 1100.0f) {
                float midiFloat = 69.0f + 12.0f * std::log2(hz / 440.0f);
                int nearestRaw = static_cast<int>(std::lround(midiFloat));
                if (autoMode) {
                    updateKeyDetection(nearestRaw);
                }
                int activeK = autoMode ? mActiveKey.load(std::memory_order_relaxed) : key;
                int activeS = autoMode ? mActiveScale.load(std::memory_order_relaxed) : scale;
                int targetM = snapMidiToScale(midiFloat, activeK, activeS);

                float semiErr = static_cast<float>(targetM) - midiFloat;
                // Humanize preserves subtle micro-vibrato when close to pitch
                float absCents = std::abs(semiErr * 100.0f);
                float vibFactor = (absCents < 18.0f * humanize) ? (absCents / std::max(1.0f, 18.0f * humanize)) : 1.0f;
                float amount = (1.0f - humanize * 0.42f) * vibFactor;

                mTargetRatio = std::clamp(std::pow(2.0f, (semiErr * amount) / 12.0f), 0.5f, 2.0f);
                mPeriodSamples = std::clamp(static_cast<float>(sr) / hz, 40.0f, 640.0f);

                mDetectedHz.store(hz, std::memory_order_relaxed);
                mDetectedMidi.store(nearestRaw, std::memory_order_relaxed);
                mTargetMidi.store(targetM, std::memory_order_relaxed);
                mCentsDev.store((midiFloat - static_cast<float>(nearestRaw)) * 100.0f, std::memory_order_relaxed);
                mWetMix = std::min(1.0f, mWetMix + 0.35f);
            } else {
                mTargetRatio = 1.0f;
                mDetectedHz.store(0.0f, std::memory_order_relaxed);
                mDetectedMidi.store(-1, std::memory_order_relaxed);
                mTargetMidi.store(-1, std::memory_order_relaxed);
                mCentsDev.store(0.0f, std::memory_order_relaxed);
                mWetMix = std::max(0.0f, mWetMix - 0.15f);
            }
        }

        // Write into pitch-shifter delay ring
        mShiftRing[mRingWrite] = x;

        // Smooth pitch ratio
        mCurrentRatio += (mTargetRatio - mCurrentRatio) * slewAlpha;

        // Period-aligned grain window (~24ms aligned to integer periods)
        float baseWin = 0.024f * sr;
        float numPeriods = std::max(1.0f, std::round(baseWin / mPeriodSamples));
        float winLen = std::clamp(numPeriods * mPeriodSamples, 0.014f * sr, 0.045f * sr);

        float phaseStep = (1.0f - mCurrentRatio) / winLen;
        mPhase += phaseStep;
        if (mPhase >= 1.0f) mPhase -= 1.0f;
        if (mPhase < 0.0f) mPhase += 1.0f;

        float phase2 = mPhase + 0.5f;
        if (phase2 >= 1.0f) phase2 -= 1.0f;

        auto readTap = [&](float p) -> float {
            float delay = p * winLen + 1.0f;
            float readPos = static_cast<float>(mRingWrite) - delay;
            while (readPos < 0.0f) readPos += static_cast<float>(kDelayRingSize);
            size_t i0 = static_cast<size_t>(readPos) % kDelayRingSize;
            size_t i1 = (i0 + 1) % kDelayRingSize;
            float frac = readPos - std::floor(readPos);
            return mShiftRing[i0] * (1.0f - frac) + mShiftRing[i1] * frac;
        };

        float w1 = 0.5f * (1.0f - std::cos(kTwoPi * mPhase));
        float w2 = 1.0f - w1;
        float shifted = readTap(mPhase) * w1 + readTap(phase2) * w2;

        monoBuffer[i] = x * (1.0f - mWetMix) + shifted * mWetMix;

        mRingWrite = (mRingWrite + 1) % kDelayRingSize;
    }
}

float GrandTuneModule::estimatePitchFastYin(int sampleRate) const {
    const size_t half = kYinWindow / 2;
    const size_t minTau = std::max<size_t>(20, static_cast<size_t>(sampleRate / 1100));
    const size_t maxTau = std::min<size_t>(half - 2, static_cast<size_t>(sampleRate / 75));
    if (maxTau <= minTau) return 0.0f;

    // RMS energy gate
    double energy = 0.0;
    for (size_t j = 0; j < half; j += 2) {
        float s = mYinBuf[(mYinWrite + j) % kYinWindow];
        energy += static_cast<double>(s) * s;
    }
    float rms = std::sqrt(static_cast<float>(energy / (half / 2)));
    if (rms < 0.006f) return 0.0f;

    std::array<float, kYinWindow / 2> cmndf{};
    cmndf[0] = 1.0f;
    double running = 0.0;

    for (size_t tau = 1; tau <= maxTau; ++tau) {
        double diff = 0.0;
        for (size_t j = 0; j < half; j += 2) {
            float a = mYinBuf[(mYinWrite + j) % kYinWindow];
            float b = mYinBuf[(mYinWrite + j + tau) % kYinWindow];
            double d = static_cast<double>(a) - static_cast<double>(b);
            diff += d * d;
        }
        running += diff;
        cmndf[tau] = (running > 0.0) ? static_cast<float>((diff * tau) / running) : 1.0f;
    }

    size_t bestTau = 0;
    for (size_t tau = minTau; tau < maxTau; ++tau) {
        if (cmndf[tau] < 0.17f) {
            while (tau + 1 < maxTau && cmndf[tau + 1] < cmndf[tau]) ++tau;
            bestTau = tau;
            break;
        }
    }
    if (bestTau == 0) return 0.0f;

    float betterTau = static_cast<float>(bestTau);
    if (bestTau > minTau && bestTau + 1 <= maxTau) {
        float s0 = cmndf[bestTau - 1];
        float s1 = cmndf[bestTau];
        float s2 = cmndf[bestTau + 1];
        float denom = 2.0f * (2.0f * s1 - s2 - s0);
        if (std::abs(denom) > 1e-6f) betterTau += (s2 - s0) / denom;
    }
    return static_cast<float>(sampleRate) / betterTau;
}

void GrandTuneModule::updateKeyDetection(int midiNote) {
    if (midiNote < 0) return;
    int pc = ((midiNote % 12) + 12) % 12;
    for (float& v : mPitchHist) v *= 0.992f;
    mPitchHist[pc] += 1.0f;
    if (++mVoicedFrames < 10) return;

    static constexpr int kMajor[12] = {1,0,1,0,1,1,0,1,0,1,0,1};
    static constexpr int kMinor[12] = {1,0,1,1,0,1,0,1,1,0,1,0};

    float bestScore = -1e9f;
    int bestKey = 0;
    int bestScale = 0;

    for (int root = 0; root < 12; ++root) {
        float majScore = 0.0f, minScore = 0.0f;
        for (int i = 0; i < 12; ++i) {
            float w = mPitchHist[(root + i) % 12];
            majScore += kMajor[i] ? w : -1.2f * w;
            minScore += kMinor[i] ? w : -1.2f * w;
        }
        if (majScore > bestScore) { bestScore = majScore; bestKey = root; bestScale = 0; }
        if (minScore > bestScore) { bestScore = minScore; bestKey = root; bestScale = 1; }
    }
    mActiveKey.store(bestKey, std::memory_order_relaxed);
    mActiveScale.store(bestScale, std::memory_order_relaxed);
}

int GrandTuneModule::snapMidiToScale(float midiFloat, int key, int scale) const {
    if (scale == 2) {
        return static_cast<int>(std::lround(midiFloat)); // Chromatic
    }
    static constexpr int kMajor[12] = {1,0,1,0,1,1,0,1,0,1,0,1};
    static constexpr int kMinor[12] = {1,0,1,1,0,1,0,1,1,0,1,0};
    static constexpr int kPenta[12] = {1,0,1,0,1,0,0,1,0,1,0,0};
    const int* mask = (scale == 1) ? kMinor : ((scale == 3) ? kPenta : kMajor);

    int center = static_cast<int>(std::lround(midiFloat));
    int bestMidi = center;
    float bestDist = 100.0f;

    for (int m = center - 4; m <= center + 4; ++m) {
        int rel = (((m - key) % 12) + 12) % 12;
        if (mask[rel]) {
            float d = std::abs(static_cast<float>(m) - midiFloat);
            if (d < bestDist) {
                bestDist = d;
                bestMidi = m;
            }
        }
    }
    return bestMidi;
}

} // namespace grand
