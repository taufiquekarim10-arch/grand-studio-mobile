#pragma once

#include "AudioEffect.h"
#include "../engine/SpscRingBuffer.h"
#include <atomic>
#include <vector>

namespace grand {

/**
 * GRAND TUNE DSP Module
 * Hatua ya 1: Imeunganishwa kwenye Audio Engine kama Insert Effect,
 * ikifanya Real-time Pitch & Musical Note Detection.
 * Hatua ya 4: Itaongezwa Pitch Correction (Retune Speed, Scale, Humanize).
 */
class GrandTuneModule : public AudioEffect {
public:
    GrandTuneModule();

    void prepare(int sampleRate) override;
    void process(float* monoBuffer, size_t numFrames) override;
    void setEnabled(bool enabled) override;
    bool isEnabled() const override;

    // Inaitwa kutoka audio thread (lock-free) kwa ajili ya live mic/track pitch analysis
    void feedAnalysis(const float* monoBuffer, size_t numFrames);

    // Inaitwa na polling thread (sio audio thread) kukokotoa Hz & MIDI note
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
