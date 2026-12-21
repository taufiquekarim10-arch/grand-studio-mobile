#include "AudioEngine.h"
#include "WavIo.h"
#include <algorithm>
#include <chrono>
#include <cmath>

namespace grand {

AudioEngine::AudioEngine() {
    // Track 1 (index 0) iko tayari kurekodi sauti mwanzo
    mTracks[0].active.store(true);
    mTracks[0].armed.store(true);
    mTracks[1].active.store(true);
}

AudioEngine::~AudioEngine() {
    stop();
}

bool AudioEngine::start() {
    std::lock_guard<std::mutex> lock(mStreamMutex);
    if (!openOutputStream()) {
        return false;
    }
    mGrandTune.prepare(mSampleRate);

    if (!mWriterRunning.load()) {
        mWriterRunning.store(true);
        mWriterThread = std::thread(&AudioEngine::writerLoop, this);
    }
    return true;
}

void AudioEngine::stop() {
    stopRecording();
    mPlaying.store(false);

    mWriterRunning.store(false);
    if (mWriterThread.joinable()) {
        mWriterThread.join();
    }

    std::lock_guard<std::mutex> lock(mStreamMutex);
    closeInputStream();
    if (mOutputStream) {
        mOutputStream->stop();
        mOutputStream->close();
        mOutputStream.reset();
    }
}

bool AudioEngine::openOutputStream() {
    if (mOutputStream) return true;

    oboe::AudioStreamBuilder builder;
    builder.setDirection(oboe::Direction::Output)
        ->setPerformanceMode(oboe::PerformanceMode::LowLatency)
        ->setSharingMode(oboe::SharingMode::Shared)
        ->setFormat(oboe::AudioFormat::Float)
        ->setChannelCount(oboe::ChannelCount::Stereo)
        ->setSampleRate(48000)
        ->setDataCallback(this)
        ->setErrorCallback(this);

    oboe::Result result = builder.openStream(mOutputStream);
    if (result != oboe::Result::OK) return false;

    mSampleRate = mOutputStream->getSampleRate();
    result = mOutputStream->requestStart();
    return result == oboe::Result::OK;
}

bool AudioEngine::openInputStream() {
    if (mInputStream) return true;

    oboe::AudioStreamBuilder builder;
    builder.setDirection(oboe::Direction::Input)
        ->setPerformanceMode(oboe::PerformanceMode::LowLatency)
        ->setSharingMode(oboe::SharingMode::Shared)
        ->setFormat(oboe::AudioFormat::Float)
        ->setChannelCount(oboe::ChannelCount::Mono)
        ->setSampleRate(mSampleRate)
        ->setInputPreset(oboe::InputPreset::VoicePerformance);

    oboe::Result result = builder.openStream(mInputStream);
    if (result != oboe::Result::OK) return false;

    return mInputStream->requestStart() == oboe::Result::OK;
}

void AudioEngine::closeInputStream() {
    if (mInputStream) {
        mInputStream->stop();
        mInputStream->close();
        mInputStream.reset();
    }
}

void AudioEngine::play() {
    mPlaying.store(true);
}

void AudioEngine::pause() {
    if (mRecording.load()) {
        stopRecording();
    }
    mPlaying.store(false);
}

void AudioEngine::stopAndRewind() {
    if (mRecording.load()) {
        stopRecording();
    }
    mPlaying.store(false);
    mPlayheadFrame.store(0);
    mMasterPeakL.store(0.0f);
    mMasterPeakR.store(0.0f);
    for (auto& t : mTracks) t.peakMeter.store(0.0f);
}

bool AudioEngine::startRecording() {
    int armed = -1;
    for (int i = 0; i < kMaxTracks; ++i) {
        if (mTracks[i].active.load() && mTracks[i].armed.load()) {
            armed = i;
            break;
        }
    }
    if (armed < 0) return false;

    std::lock_guard<std::mutex> lock(mStreamMutex);
    if (!openInputStream()) {
        return false;
    }

    mRecordRing.clear();
    mArmedTrackIdx.store(armed);
    mRecordWriteFrame.store(mPlayheadFrame.load());
    mRecording.store(true);
    mPlaying.store(true);
    return true;
}

void AudioEngine::stopRecording() {
    mRecording.store(false);
    std::lock_guard<std::mutex> lock(mStreamMutex);
    closeInputStream();
}

int AudioEngine::addTrack() {
    for (int i = 0; i < kMaxTracks; ++i) {
        if (!mTracks[i].active.load()) {
            mTracks[i].buffer.clear();
            mTracks[i].muted.store(false);
            mTracks[i].solo.store(false);
            mTracks[i].armed.store(false);
            mTracks[i].gain.store(0.85f);
            mTracks[i].pan.store(0.0f);
            mTracks[i].peakMeter.store(0.0f);
            mTracks[i].active.store(true);
            return i;
        }
    }
    return -1;
}

void AudioEngine::removeTrack(int trackIndex) {
    if (trackIndex < 0 || trackIndex >= kMaxTracks) return;
    if (mRecording.load() && mArmedTrackIdx.load() == trackIndex) {
        stopRecording();
    }
    mTracks[trackIndex].active.store(false);
    mTracks[trackIndex].armed.store(false);
    mTracks[trackIndex].buffer.clear();
}

void AudioEngine::setTrackGain(int trackIndex, float gain) {
    if (trackIndex >= 0 && trackIndex < kMaxTracks) {
        mTracks[trackIndex].gain.store(std::clamp(gain, 0.0f, 1.5f));
    }
}

void AudioEngine::setTrackPan(int trackIndex, float pan) {
    if (trackIndex >= 0 && trackIndex < kMaxTracks) {
        mTracks[trackIndex].pan.store(std::clamp(pan, -1.0f, 1.0f));
    }
}

void AudioEngine::setTrackMute(int trackIndex, bool muted) {
    if (trackIndex >= 0 && trackIndex < kMaxTracks) {
        mTracks[trackIndex].muted.store(muted);
    }
}

void AudioEngine::setTrackSolo(int trackIndex, bool solo) {
    if (trackIndex >= 0 && trackIndex < kMaxTracks) {
        mTracks[trackIndex].solo.store(solo);
    }
}

void AudioEngine::setTrackArmed(int trackIndex, bool armed) {
    if (trackIndex < 0 || trackIndex >= kMaxTracks) return;
    if (armed) {
        // Track moja tu iwe armed kwa wakati mmoja
        for (int i = 0; i < kMaxTracks; ++i) {
            mTracks[i].armed.store(i == trackIndex);
        }
    } else {
        mTracks[trackIndex].armed.store(false);
    }
}

void AudioEngine::setMonitorEnabled(bool enabled) {
    mMonitorEnabled.store(enabled);
}

void AudioEngine::setGrandTuneEnabled(bool enabled) {
    mGrandTune.setEnabled(enabled);
}

void AudioEngine::pollAnalysis() {
    mGrandTune.updatePitchAnalysis();
}

long long AudioEngine::getMaxFrames() const {
    size_t maxF = 0;
    for (const auto& t : mTracks) {
        if (t.active.load()) {
            maxF = std::max(maxF, t.buffer.getTotalFrames());
        }
    }
    return static_cast<long long>(maxF);
}

float AudioEngine::getTrackPeak(int trackIndex) const {
    if (trackIndex < 0 || trackIndex >= kMaxTracks) return 0.0f;
    return mTracks[trackIndex].peakMeter.load(std::memory_order_relaxed);
}

std::vector<float> AudioEngine::getTrackWaveform(int trackIndex, int numBins) const {
    if (trackIndex < 0 || trackIndex >= kMaxTracks || numBins <= 0) return {};
    return mTracks[trackIndex].buffer.computeWaveformPeaks(static_cast<size_t>(numBins));
}

void AudioEngine::writerLoop() {
    while (mWriterRunning.load()) {
        float sample = 0.0f;
        int drained = 0;
        int trackIdx = mArmedTrackIdx.load();
        size_t writePos = mRecordWriteFrame.load();

        while (mRecordRing.pop(sample)) {
            if (trackIdx >= 0 && trackIdx < kMaxTracks) {
                mTracks[trackIdx].buffer.writeSample(writePos, sample);
                ++writePos;
            }
            ++drained;
            if (drained >= 2048) break;
        }
        mRecordWriteFrame.store(writePos);

        if (drained == 0) {
            std::this_thread::sleep_for(std::chrono::milliseconds(4));
        }
    }
}

float AudioEngine::softClip(float x) {
    if (x > 0.92f || x < -0.92f) {
        return std::tanh(x);
    }
    return x;
}

oboe::DataCallbackResult AudioEngine::onAudioReady(
    oboe::AudioStream* /*audioStream*/,
    void* audioData,
    int32_t numFrames
) {
    auto* out = static_cast<float*>(audioData);
    const int32_t totalSamples = numFrames * 2;
    std::fill(out, out + totalSamples, 0.0f);

    const bool recording = mRecording.load(std::memory_order_relaxed);
    const bool playing = mPlaying.load(std::memory_order_relaxed);

    // 1. Soma microphone kama inarekodi
    if (recording && mInputStream) {
        int32_t framesToRead = std::min<int32_t>(numFrames, static_cast<int32_t>(mMicScratch.size()));
        auto result = mInputStream->read(mMicScratch.data(), framesToRead, 0);
        if (result) {
            int32_t readCount = result.value();
            if (readCount > 0) {
                mRecordRing.pushBulk(mMicScratch.data(), static_cast<size_t>(readCount));
                mGrandTune.feedAnalysis(mMicScratch.data(), static_cast<size_t>(readCount));

                if (mMonitorEnabled.load(std::memory_order_relaxed)) {
                    for (int32_t i = 0; i < readCount; ++i) {
                        float m = mMicScratch[i] * 0.8f;
                        out[i * 2] += m;
                        out[i * 2 + 1] += m;
                    }
                }
            }
        }
    }

    // 2. Mix Tracks zote zinazocheza
    if (playing) {
        bool anySolo = false;
        for (const auto& t : mTracks) {
            if (t.active.load(std::memory_order_relaxed) && t.solo.load(std::memory_order_relaxed)) {
                anySolo = true;
                break;
            }
        }

        const size_t playhead = mPlayheadFrame.load(std::memory_order_relaxed);
        const int armedIdx = mArmedTrackIdx.load(std::memory_order_relaxed);

        for (int ti = 0; ti < kMaxTracks; ++ti) {
            auto& track = mTracks[ti];
            if (!track.active.load(std::memory_order_relaxed)) continue;
            if (recording && ti == armedIdx) {
                track.peakMeter.store(0.0f, std::memory_order_relaxed);
                continue;
            }
            if (track.muted.load(std::memory_order_relaxed) ||
                (anySolo && !track.solo.load(std::memory_order_relaxed))) {
                track.peakMeter.store(0.0f, std::memory_order_relaxed);
                continue;
            }

            const float gain = track.gain.load(std::memory_order_relaxed);
            const float pan = track.pan.load(std::memory_order_relaxed);
            const float leftGain = gain * std::min(1.0f, 1.0f - pan);
            const float rightGain = gain * std::min(1.0f, 1.0f + pan);

            float trackPeak = 0.0f;
            for (int32_t i = 0; i < numFrames; ++i) {
                float s = track.buffer.readSample(playhead + static_cast<size_t>(i));
                float a = std::abs(s) * gain;
                if (a > trackPeak) trackPeak = a;

                out[i * 2] += s * leftGain;
                out[i * 2 + 1] += s * rightGain;
            }
            track.peakMeter.store(std::min(1.0f, trackPeak), std::memory_order_relaxed);
        }

        mPlayheadFrame.store(playhead + static_cast<size_t>(numFrames), std::memory_order_relaxed);
    }

    // 3. Master Safety Soft-Limiter & Peak Meters
    float peakL = 0.0f;
    float peakR = 0.0f;
    for (int32_t i = 0; i < numFrames; ++i) {
        float l = softClip(out[i * 2]);
        float r = softClip(out[i * 2 + 1]);
        out[i * 2] = l;
        out[i * 2 + 1] = r;
        if (std::abs(l) > peakL) peakL = std::abs(l);
        if (std::abs(r) > peakR) peakR = std::abs(r);
    }

    float prevL = mMasterPeakL.load(std::memory_order_relaxed) * 0.85f;
    float prevR = mMasterPeakR.load(std::memory_order_relaxed) * 0.85f;
    mMasterPeakL.store(std::max(peakL, prevL), std::memory_order_relaxed);
    mMasterPeakR.store(std::max(peakR, prevR), std::memory_order_relaxed);

    return oboe::DataCallbackResult::Continue;
}

bool AudioEngine::exportMixdownWav(const std::string& outputPath) {
    size_t maxFrames = static_cast<size_t>(getMaxFrames());
    if (maxFrames == 0) return false;

    bool anySolo = false;
    for (const auto& t : mTracks) {
        if (t.active.load() && t.solo.load()) {
            anySolo = true;
            break;
        }
    }

    std::vector<float> stereoMix(maxFrames * 2, 0.0f);
    for (int ti = 0; ti < kMaxTracks; ++ti) {
        const auto& track = mTracks[ti];
        if (!track.active.load()) continue;
        if (track.muted.load() || (anySolo && !track.solo.load())) continue;

        const float gain = track.gain.load();
        const float pan = track.pan.load();
        const float leftGain = gain * std::min(1.0f, 1.0f - pan);
        const float rightGain = gain * std::min(1.0f, 1.0f + pan);
        const size_t trackLen = track.buffer.getTotalFrames();

        for (size_t i = 0; i < trackLen; ++i) {
            float s = track.buffer.readSample(i);
            stereoMix[i * 2] += s * leftGain;
            stereoMix[i * 2 + 1] += s * rightGain;
        }
    }

    for (float& s : stereoMix) {
        s = softClip(s);
    }

    return WavWriter::writeStereo16(outputPath, stereoMix.data(), maxFrames, mSampleRate);
}

void AudioEngine::onErrorAfterClose(oboe::AudioStream* /*audioStream*/, oboe::Result /*error*/) {
    std::lock_guard<std::mutex> lock(mStreamMutex);
    mOutputStream.reset();
    openOutputStream();
}

} // namespace grand
