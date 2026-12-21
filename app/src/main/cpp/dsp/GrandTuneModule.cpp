#include "GrandTuneModule.h"
#include <algorithm>
#include <cmath>

namespace grand {

GrandTuneModule::GrandTuneModule()
    : mWindow(kAnalysisWindow, 0.0f) {}

void GrandTuneModule::prepare(int sampleRate) {
    mSampleRate.store(sampleRate > 0 ? sampleRate : 48000, std::memory_order_relaxed);
    mRing.clear();
    std::fill(mWindow.begin(), mWindow.end(), 0.0f);
    mWritePos = 0;
}

void GrandTuneModule::setEnabled(bool enabled) {
    mEnabled.store(enabled, std::memory_order_relaxed);
    if (!enabled) {
        mDetectedHz.store(0.0f, std::memory_order_relaxed);
        mDetectedMidi.store(-1, std::memory_order_relaxed);
        mCentsDev.store(0.0f, std::memory_order_relaxed);
    }
}

bool GrandTuneModule::isEnabled() const {
    return mEnabled.load(std::memory_order_relaxed);
}

void GrandTuneModule::process(float* monoBuffer, size_t numFrames) {
    if (!mEnabled.load(std::memory_order_relaxed)) return;
    feedAnalysis(monoBuffer, numFrames);
    // Hatua ya 4 itaongeza PSOLA pitch-shifting hapa
}

void GrandTuneModule::feedAnalysis(const float* monoBuffer, size_t numFrames) {
    if (!mEnabled.load(std::memory_order_relaxed)) return;
    mRing.pushBulk(monoBuffer, numFrames);
}

void GrandTuneModule::updatePitchAnalysis() {
    if (!mEnabled.load(std::memory_order_relaxed)) return;

    float sample = 0.0f;
    bool gotSamples = false;
    while (mRing.pop(sample)) {
        mWindow[mWritePos] = sample;
        mWritePos = (mWritePos + 1) % kAnalysisWindow;
        gotSamples = true;
    }

    if (!gotSamples) return;

    // Linearize circular window
    std::vector<float> ordered(kAnalysisWindow);
    for (size_t i = 0; i < kAnalysisWindow; ++i) {
        ordered[i] = mWindow[(mWritePos + i) % kAnalysisWindow];
    }

    // Check RMS gate (-45 dBFS threshold)
    double energy = 0.0;
    for (float s : ordered) energy += static_cast<double>(s) * s;
    float rms = std::sqrt(static_cast<float>(energy / kAnalysisWindow));
    if (rms < 0.0055f) {
        mDetectedHz.store(0.0f, std::memory_order_relaxed);
        mDetectedMidi.store(-1, std::memory_order_relaxed);
        mCentsDev.store(0.0f, std::memory_order_relaxed);
        return;
    }

    int sr = mSampleRate.load(std::memory_order_relaxed);
    float hz = estimatePitchYin(ordered.data(), kAnalysisWindow, sr);
    if (hz >= 65.0f && hz <= 1200.0f) {
        float midiFloat = 69.0f + 12.0f * std::log2(hz / 440.0f);
        int nearestMidi = static_cast<int>(std::lround(midiFloat));
        float cents = (midiFloat - static_cast<float>(nearestMidi)) * 100.0f;

        mDetectedHz.store(hz, std::memory_order_relaxed);
        mDetectedMidi.store(nearestMidi, std::memory_order_relaxed);
        mCentsDev.store(cents, std::memory_order_relaxed);
    } else {
        mDetectedHz.store(0.0f, std::memory_order_relaxed);
        mDetectedMidi.store(-1, std::memory_order_relaxed);
        mCentsDev.store(0.0f, std::memory_order_relaxed);
    }
}

float GrandTuneModule::estimatePitchYin(const float* buffer, size_t size, int sampleRate) const {
    const size_t halfSize = size / 2;
    const size_t minTau = std::max<size_t>(16, static_cast<size_t>(sampleRate / 1200));
    const size_t maxTau = std::min<size_t>(halfSize - 1, static_cast<size_t>(sampleRate / 65));
    if (maxTau <= minTau) return 0.0f;

    std::vector<float> cmndf(maxTau + 1, 1.0f);
    double runningSum = 0.0;

    for (size_t tau = 1; tau <= maxTau; ++tau) {
        double diffSum = 0.0;
        for (size_t j = 0; j < halfSize; ++j) {
            double d = static_cast<double>(buffer[j]) - static_cast<double>(buffer[j + tau]);
            diffSum += d * d;
        }
        runningSum += diffSum;
        if (runningSum > 0.0) {
            cmndf[tau] = static_cast<float>((diffSum * tau) / runningSum);
        }
    }

    constexpr float kThreshold = 0.16f;
    size_t bestTau = 0;
    for (size_t tau = minTau; tau < maxTau; ++tau) {
        if (cmndf[tau] < kThreshold) {
            while (tau + 1 < maxTau && cmndf[tau + 1] < cmndf[tau]) {
                ++tau;
            }
            bestTau = tau;
            break;
        }
    }

    if (bestTau == 0) return 0.0f;

    // Parabolic interpolation for sub-sample accuracy
    float betterTau = static_cast<float>(bestTau);
    if (bestTau > minTau && bestTau + 1 <= maxTau) {
        float s0 = cmndf[bestTau - 1];
        float s1 = cmndf[bestTau];
        float s2 = cmndf[bestTau + 1];
        float denom = 2.0f * (2.0f * s1 - s2 - s0);
        if (std::abs(denom) > 1e-6f) {
            betterTau += (s2 - s0) / denom;
        }
    }

    return static_cast<float>(sampleRate) / betterTau;
}

} // namespace grand
