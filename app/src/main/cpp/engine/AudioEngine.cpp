#include "AudioEngine.h"
#include "WavIo.h"
#include <algorithm>
#include <chrono>
#include <cmath>

namespace grand {

AudioEngine::AudioEngine() {
    mTracks[0].active.store(true);
    mTracks[0].armed.store(true);
    mTracks[0].routeBus.store(1); // Vocal Bus
    mTracks[1].active.store(true);
    mTracks[1].routeBus.store(2); // Beat Bus

    mBusGain[0].store(1.0f);
    mBusGain[1].store(1.0f);
    mBusGain[2].store(1.0f);
}

AudioEngine::~AudioEngine() {
    stop();
}

bool AudioEngine::start() {
    std::lock_guard<std::mutex> lock(mStreamMutex);
    if (!openOutputStream()) return false;

    for (auto& t : mTracks) t.prepareEffects(mSampleRate);
    mReverb.prepare(mSampleRate);
    mDelay.prepare(mSampleRate);
    mMasterEqL.prepare(mSampleRate);
    mMasterEqR.prepare(mSampleRate);
    mMasterLimiter.prepare(mSampleRate);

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
    if (mWriterThread.joinable()) mWriterThread.join();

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

    if (builder.openStream(mOutputStream) != oboe::Result::OK) return false;
    mSampleRate = mOutputStream->getSampleRate();
    return mOutputStream->requestStart() == oboe::Result::OK;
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

    if (builder.openStream(mInputStream) != oboe::Result::OK) return false;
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
    if (mRecording.load()) stopRecording();
    mPlaying.store(false);
}

void AudioEngine::stopAndRewind() {
    if (mRecording.load()) stopRecording();
    mPlaying.store(false);
    mPlayheadFrame.store(0);
    mMasterPeakL.store(0.0f);
    mMasterPeakR.store(0.0f);
    mMasterRmsL.store(0.0f);
    mMasterRmsR.store(0.0f);
    for (auto& t : mTracks) t.peakMeter.store(0.0f);
}

void AudioEngine::seekToFrame(long long frame) {
    mPlayheadFrame.store(static_cast<size_t>(std::max(0LL, frame)));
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

    int freeClip = -1;
    ChunkedAudioBuffer* rawBuf = nullptr;
    {
        std::lock_guard<std::mutex> editLock(mEditMutex);
        for (int c = 0; c < AudioTrack::kMaxClips; ++c) {
            if (!mTracks[armed].clips[c].active.load()) {
                freeClip = c;
                break;
            }
        }
        if (freeClip < 0) return false;

        auto buf = std::make_unique<ChunkedAudioBuffer>();
        rawBuf = buf.get();
        mBufferPool.push_back(std::move(buf));

        auto& slot = mTracks[armed].clips[freeClip];
        slot.startFrame.store(mPlayheadFrame.load());
        slot.trimStartFrame.store(0);
        slot.lengthFrames.store(0);
        slot.source.store(rawBuf, std::memory_order_release);
        slot.name = "Mic Rec";
        slot.active.store(true, std::memory_order_release);
    }

    std::lock_guard<std::mutex> lock(mStreamMutex);
    if (!openInputStream()) {
        mTracks[armed].clips[freeClip].active.store(false);
        return false;
    }

    mRecordRing.clear();
    mRecordTrackIdx.store(armed);
    mRecordClipIdx.store(freeClip);
    mRecordBufWriteIdx.store(0);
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
    std::lock_guard<std::mutex> lock(mEditMutex);
    for (int i = 0; i < kMaxTracks; ++i) {
        if (!mTracks[i].active.load()) {
            for (auto& c : mTracks[i].clips) c.active.store(false);
            mTracks[i].muted.store(false);
            mTracks[i].solo.store(false);
            mTracks[i].armed.store(false);
            mTracks[i].gain.store(0.85f);
            mTracks[i].pan.store(0.0f);
            mTracks[i].routeBus.store(0);
            mTracks[i].sendReverb.store(0.0f);
            mTracks[i].sendDelay.store(0.0f);
            mTracks[i].peakMeter.store(0.0f);
            mTracks[i].prepareEffects(mSampleRate);
            mTracks[i].active.store(true);
            return i;
        }
    }
    return -1;
}

void AudioEngine::removeTrack(int trackIndex) {
    if (trackIndex < 0 || trackIndex >= kMaxTracks) return;
    if (mRecording.load() && mRecordTrackIdx.load() == trackIndex) stopRecording();
    std::lock_guard<std::mutex> lock(mEditMutex);
    mTracks[trackIndex].active.store(false);
    mTracks[trackIndex].armed.store(false);
    for (auto& c : mTracks[trackIndex].clips) c.active.store(false);
}

void AudioEngine::setTrackGain(int idx, float g) {
    if (idx >= 0 && idx < kMaxTracks) mTracks[idx].gain.store(std::clamp(g, 0.0f, 1.5f));
}
void AudioEngine::setTrackPan(int idx, float p) {
    if (idx >= 0 && idx < kMaxTracks) mTracks[idx].pan.store(std::clamp(p, -1.0f, 1.0f));
}
void AudioEngine::setTrackMute(int idx, bool m) {
    if (idx >= 0 && idx < kMaxTracks) mTracks[idx].muted.store(m);
}
void AudioEngine::setTrackSolo(int idx, bool s) {
    if (idx >= 0 && idx < kMaxTracks) mTracks[idx].solo.store(s);
}
void AudioEngine::setTrackArmed(int idx, bool a) {
    if (idx < 0 || idx >= kMaxTracks) return;
    if (a) {
        for (int i = 0; i < kMaxTracks; ++i) mTracks[i].armed.store(i == idx);
    } else {
        mTracks[idx].armed.store(false);
    }
}
void AudioEngine::setTrackRoute(int idx, int busIdx) {
    if (idx >= 0 && idx < kMaxTracks) mTracks[idx].routeBus.store(std::clamp(busIdx, 0, 2));
}
void AudioEngine::setTrackSendReverb(int idx, float level) {
    if (idx >= 0 && idx < kMaxTracks) mTracks[idx].sendReverb.store(std::clamp(level, 0.0f, 1.0f));
}
void AudioEngine::setTrackSendDelay(int idx, float level) {
    if (idx >= 0 && idx < kMaxTracks) mTracks[idx].sendDelay.store(std::clamp(level, 0.0f, 1.0f));
}

int AudioEngine::importClipToTrack(int trackIndex, const float* samples, size_t count, long long startFrame, const std::string& name) {
    if (trackIndex < 0 || trackIndex >= kMaxTracks || !samples || count == 0) return -1;
    std::lock_guard<std::mutex> lock(mEditMutex);
    if (!mTracks[trackIndex].active.load()) return -1;

    int freeClip = -1;
    for (int c = 0; c < AudioTrack::kMaxClips; ++c) {
        if (!mTracks[trackIndex].clips[c].active.load()) {
            freeClip = c;
            break;
        }
    }
    if (freeClip < 0) return -1;

    auto buf = std::make_unique<ChunkedAudioBuffer>();
    for (size_t i = 0; i < count; ++i) {
        buf->writeSample(i, samples[i]);
    }
    ChunkedAudioBuffer* rawBuf = buf.get();
    mBufferPool.push_back(std::move(buf));

    auto& slot = mTracks[trackIndex].clips[freeClip];
    slot.startFrame.store(static_cast<size_t>(std::max(0LL, startFrame)));
    slot.trimStartFrame.store(0);
    slot.lengthFrames.store(count);
    slot.source.store(rawBuf, std::memory_order_release);
    slot.name = name;
    slot.active.store(true, std::memory_order_release);
    return freeClip;
}

bool AudioEngine::moveClip(int trackIndex, int clipIndex, long long newStartFrame) {
    if (trackIndex < 0 || trackIndex >= kMaxTracks || clipIndex < 0 || clipIndex >= AudioTrack::kMaxClips) return false;
    std::lock_guard<std::mutex> lock(mEditMutex);
    auto& clip = mTracks[trackIndex].clips[clipIndex];
    if (!clip.active.load()) return false;
    clip.startFrame.store(static_cast<size_t>(std::max(0LL, newStartFrame)));
    return true;
}

bool AudioEngine::trimClip(int trackIndex, int clipIndex, long long newStartFrame, long long newTrimStart, long long newLength) {
    if (trackIndex < 0 || trackIndex >= kMaxTracks || clipIndex < 0 || clipIndex >= AudioTrack::kMaxClips) return false;
    std::lock_guard<std::mutex> lock(mEditMutex);
    auto& clip = mTracks[trackIndex].clips[clipIndex];
    if (!clip.active.load()) return false;
    ChunkedAudioBuffer* src = clip.source.load();
    if (!src) return false;

    size_t total = src->getTotalFrames();
    size_t trimS = static_cast<size_t>(std::clamp<long long>(newTrimStart, 0, static_cast<long long>(total)));
    size_t maxLen = (total > trimS) ? (total - trimS) : 0;
    size_t len = static_cast<size_t>(std::clamp<long long>(newLength, 1, static_cast<long long>(std::max<size_t>(1, maxLen))));
    clip.startFrame.store(static_cast<size_t>(std::max(0LL, newStartFrame)));
    clip.trimStartFrame.store(trimS);
    clip.lengthFrames.store(len);
    return true;
}

int AudioEngine::splitClip(int trackIndex, int clipIndex, long long splitFrame) {
    if (trackIndex < 0 || trackIndex >= kMaxTracks || clipIndex < 0 || clipIndex >= AudioTrack::kMaxClips) return -1;
    std::lock_guard<std::mutex> lock(mEditMutex);
    auto& left = mTracks[trackIndex].clips[clipIndex];
    if (!left.active.load()) return -1;

    long long start = static_cast<long long>(left.startFrame.load());
    long long len = static_cast<long long>(left.lengthFrames.load());
    if (splitFrame <= start + 240 || splitFrame >= start + len - 240) return -1;

    int freeClip = -1;
    for (int c = 0; c < AudioTrack::kMaxClips; ++c) {
        if (!mTracks[trackIndex].clips[c].active.load()) {
            freeClip = c;
            break;
        }
    }
    if (freeClip < 0) return -1;

    size_t leftLen = static_cast<size_t>(splitFrame - start);
    size_t rightLen = static_cast<size_t>(len) - leftLen;
    size_t origTrim = left.trimStartFrame.load();

    auto& right = mTracks[trackIndex].clips[freeClip];
    right.source.store(left.source.load(), std::memory_order_release);
    right.startFrame.store(static_cast<size_t>(splitFrame));
    right.trimStartFrame.store(origTrim + leftLen);
    right.lengthFrames.store(rightLen);
    right.name = left.name + " (2)";
    right.active.store(true, std::memory_order_release);

    left.lengthFrames.store(leftLen);
    return freeClip;
}

bool AudioEngine::deleteClip(int trackIndex, int clipIndex) {
    if (trackIndex < 0 || trackIndex >= kMaxTracks || clipIndex < 0 || clipIndex >= AudioTrack::kMaxClips) return false;
    std::lock_guard<std::mutex> lock(mEditMutex);
    mTracks[trackIndex].clips[clipIndex].active.store(false);
    return true;
}

std::vector<ClipInfo> AudioEngine::getTrackClips(int trackIndex) {
    std::vector<ClipInfo> list;
    if (trackIndex < 0 || trackIndex >= kMaxTracks) return list;
    std::lock_guard<std::mutex> lock(mEditMutex);
    for (int c = 0; c < AudioTrack::kMaxClips; ++c) {
        const auto& slot = mTracks[trackIndex].clips[c];
        if (!slot.active.load()) continue;
        ChunkedAudioBuffer* src = slot.source.load();
        list.push_back(ClipInfo{
            c,
            static_cast<long long>(slot.startFrame.load()),
            static_cast<long long>(slot.trimStartFrame.load()),
            static_cast<long long>(slot.lengthFrames.load()),
            src ? static_cast<long long>(src->getTotalFrames()) : 0LL,
            slot.name
        });
    }
    return list;
}

std::vector<float> AudioEngine::getClipWaveform(int trackIndex, int clipIndex, int numBins) const {
    if (trackIndex < 0 || trackIndex >= kMaxTracks || clipIndex < 0 || clipIndex >= AudioTrack::kMaxClips || numBins <= 0) return {};
    const auto& slot = mTracks[trackIndex].clips[clipIndex];
    if (!slot.active.load()) return {};
    ChunkedAudioBuffer* src = slot.source.load();
    if (!src) return {};
    return src->computePeaksRange(slot.trimStartFrame.load(), slot.lengthFrames.load(), static_cast<size_t>(numBins));
}

void AudioEngine::setTrackNoiseReducer(int idx, bool enabled, float threshDb, float amount) {
    if (idx >= 0 && idx < kMaxTracks) {
        mTracks[idx].noiseReducer.setParams(threshDb, amount);
        mTracks[idx].noiseReducer.setEnabled(enabled);
    }
}
void AudioEngine::setTrackEq(int idx, bool enabled, float lowDb, float midDb, float highDb) {
    if (idx >= 0 && idx < kMaxTracks) {
        mTracks[idx].eq.setGains(lowDb, midDb, highDb);
        mTracks[idx].eq.setEnabled(enabled);
    }
}
void AudioEngine::setTrackCompressor(int idx, bool enabled, float threshDb, float ratio, float makeupDb) {
    if (idx >= 0 && idx < kMaxTracks) {
        mTracks[idx].compressor.setParams(threshDb, ratio, makeupDb);
        mTracks[idx].compressor.setEnabled(enabled);
    }
}
void AudioEngine::setTrackGrandTune(int idx, bool enabled, bool autoKey, int key, int scale, float retuneSpeed, float humanize) {
    if (idx >= 0 && idx < kMaxTracks) {
        mTracks[idx].grandTune.setAutoKeyMode(autoKey);
        mTracks[idx].grandTune.setManualKey(key);
        mTracks[idx].grandTune.setManualScale(scale);
        mTracks[idx].grandTune.setRetuneSpeed(retuneSpeed);
        mTracks[idx].grandTune.setHumanize(humanize);
        mTracks[idx].grandTune.setEnabled(enabled);
    }
}

void AudioEngine::setReverbParams(float roomSize, float damping, float wet) {
    mReverb.setParams(roomSize, damping, wet);
}
void AudioEngine::setDelayParams(float timeMs, float feedback, float wet) {
    mDelay.setParams(timeMs, feedback, wet);
}
void AudioEngine::setSubBusGain(int busIdx, float gain) {
    if (busIdx >= 1 && busIdx <= 2) mBusGain[busIdx].store(std::clamp(gain, 0.0f, 1.5f));
}
void AudioEngine::setMasterEq(bool enabled, float lowDb, float midDb, float highDb) {
    mMasterEqL.setGains(lowDb, midDb, highDb);
    mMasterEqR.setGains(lowDb, midDb, highDb);
    mMasterEqL.setEnabled(enabled);
    mMasterEqR.setEnabled(enabled);
}
void AudioEngine::setMasterLimiter(bool enabled, float driveDb, float ceilingDb) {
    mMasterLimiter.setParams(driveDb, ceilingDb);
    mMasterLimiter.setEnabled(enabled);
}

long long AudioEngine::getMaxFrames() const {
    size_t maxF = 0;
    for (const auto& t : mTracks) {
        if (t.active.load()) maxF = std::max(maxF, t.getMaxEndFrame());
    }
    return static_cast<long long>(maxF);
}

float AudioEngine::getTrackPeak(int trackIndex) const {
    if (trackIndex < 0 || trackIndex >= kMaxTracks) return 0.0f;
    return mTracks[trackIndex].peakMeter.load(std::memory_order_relaxed);
}

float AudioEngine::getGrandTunePitchHz(int idx) const {
    return (idx >= 0 && idx < kMaxTracks) ? mTracks[idx].grandTune.getDetectedPitchHz() : 0.0f;
}
int AudioEngine::getGrandTuneDetectedMidi(int idx) const {
    return (idx >= 0 && idx < kMaxTracks) ? mTracks[idx].grandTune.getDetectedMidiNote() : -1;
}
int AudioEngine::getGrandTuneTargetMidi(int idx) const {
    return (idx >= 0 && idx < kMaxTracks) ? mTracks[idx].grandTune.getTargetMidiNote() : -1;
}
float AudioEngine::getGrandTuneCents(int idx) const {
    return (idx >= 0 && idx < kMaxTracks) ? mTracks[idx].grandTune.getCentsDeviation() : 0.0f;
}
int AudioEngine::getGrandTuneActiveKey(int idx) const {
    return (idx >= 0 && idx < kMaxTracks) ? mTracks[idx].grandTune.getActiveKey() : 0;
}
int AudioEngine::getGrandTuneActiveScale(int idx) const {
    return (idx >= 0 && idx < kMaxTracks) ? mTracks[idx].grandTune.getActiveScale() : 0;
}

void AudioEngine::writerLoop() {
    while (mWriterRunning.load()) {
        float sample = 0.0f;
        int drained = 0;
        int tIdx = mRecordTrackIdx.load();
        int cIdx = mRecordClipIdx.load();
        size_t wIdx = mRecordBufWriteIdx.load();

        ChunkedAudioBuffer* buf = nullptr;
        if (tIdx >= 0 && tIdx < kMaxTracks && cIdx >= 0 && cIdx < AudioTrack::kMaxClips) {
            buf = mTracks[tIdx].clips[cIdx].source.load(std::memory_order_acquire);
        }

        while (mRecordRing.pop(sample)) {
            if (buf) {
                buf->writeSample(wIdx, sample);
                ++wIdx;
                mTracks[tIdx].clips[cIdx].lengthFrames.store(wIdx, std::memory_order_release);
            }
            if (++drained >= 2048) break;
        }
        mRecordBufWriteIdx.store(wIdx);

        if (drained == 0) {
            std::this_thread::sleep_for(std::chrono::milliseconds(4));
        }
    }
}

void AudioEngine::renderBlock(size_t startFrame, int32_t numFrames, float* stereoOut, bool includeLiveMic) {
    const size_t n = std::min<size_t>(static_cast<size_t>(numFrames), kMaxBlock);
    std::fill_n(mSendRevL.data(), n, 0.0f);
    std::fill_n(mSendRevR.data(), n, 0.0f);
    std::fill_n(mSendDelL.data(), n, 0.0f);
    std::fill_n(mSendDelR.data(), n, 0.0f);
    std::fill_n(mBus1L.data(), n, 0.0f);
    std::fill_n(mBus1R.data(), n, 0.0f);
    std::fill_n(mBus2L.data(), n, 0.0f);
    std::fill_n(mBus2R.data(), n, 0.0f);
    std::fill_n(mMasterL.data(), n, 0.0f);
    std::fill_n(mMasterR.data(), n, 0.0f);

    const bool recording = includeLiveMic && mRecording.load(std::memory_order_relaxed);
    const int recTrack = mRecordTrackIdx.load(std::memory_order_relaxed);

    // 1. Live Microphone Input (Record + Live Monitor FX)
    int32_t micFramesRead = 0;
    if (recording && mInputStream) {
        auto res = mInputStream->read(mMicScratch.data(), static_cast<int32_t>(n), 0);
        if (res && res.value() > 0) {
            micFramesRead = res.value();
            mRecordRing.pushBulk(mMicScratch.data(), static_cast<size_t>(micFramesRead));
        }
    }

    // 2. Check Solo
    bool anySolo = false;
    for (const auto& t : mTracks) {
        if (t.active.load(std::memory_order_relaxed) && t.solo.load(std::memory_order_relaxed)) {
            anySolo = true;
            break;
        }
    }

    // 3. Process Tracks
    for (int ti = 0; ti < kMaxTracks; ++ti) {
        auto& track = mTracks[ti];
        if (!track.active.load(std::memory_order_relaxed)) continue;

        const bool isLiveMonitorTrack = (recording && ti == recTrack && mMonitorEnabled.load(std::memory_order_relaxed));
        if (track.muted.load(std::memory_order_relaxed) ||
            (anySolo && !track.solo.load(std::memory_order_relaxed))) {
            track.peakMeter.store(0.0f, std::memory_order_relaxed);
            continue;
        }

        std::fill_n(mTrackScratch.data(), n, 0.0f);
        bool hasAudio = false;

        if (isLiveMonitorTrack && micFramesRead > 0) {
            std::copy_n(mMicScratch.data(), static_cast<size_t>(micFramesRead), mTrackScratch.data());
            hasAudio = true;
        }

        if (!(recording && ti == recTrack)) {
            for (int ci = 0; ci < AudioTrack::kMaxClips; ++ci) {
                const auto& clip = track.clips[ci];
                if (!clip.active.load(std::memory_order_acquire)) continue;
                ChunkedAudioBuffer* src = clip.source.load(std::memory_order_acquire);
                if (!src) continue;

                size_t cStart = clip.startFrame.load(std::memory_order_relaxed);
                size_t cTrim = clip.trimStartFrame.load(std::memory_order_relaxed);
                size_t cLen = clip.lengthFrames.load(std::memory_order_relaxed);
                size_t cEnd = cStart + cLen;

                if (startFrame + n <= cStart || startFrame >= cEnd) continue;

                size_t overlapStart = std::max(startFrame, cStart);
                size_t overlapEnd = std::min(startFrame + n, cEnd);
                for (size_t f = overlapStart; f < overlapEnd; ++f) {
                    size_t bufIdx = (f - cStart) + cTrim;
                    mTrackScratch[f - startFrame] += src->readSample(bufIdx);
                }
                hasAudio = true;
            }
        }

        if (hasAudio || track.grandTune.isEnabled()) {
            // Insert FX Chain: NoiseReducer -> GRAND TUNE -> EQ -> Compressor
            track.noiseReducer.process(mTrackScratch.data(), n);
            track.grandTune.process(mTrackScratch.data(), n);
            track.eq.process(mTrackScratch.data(), n);
            track.compressor.process(mTrackScratch.data(), n);
        }

        const float gain = track.gain.load(std::memory_order_relaxed);
        const float pan = track.pan.load(std::memory_order_relaxed);
        const float leftGain = gain * std::min(1.0f, 1.0f - pan);
        const float rightGain = gain * std::min(1.0f, 1.0f + pan);
        const float sRev = track.sendReverb.load(std::memory_order_relaxed);
        const float sDel = track.sendDelay.load(std::memory_order_relaxed);
        const int bus = track.routeBus.load(std::memory_order_relaxed);

        float* targetL = (bus == 1) ? mBus1L.data() : ((bus == 2) ? mBus2L.data() : mMasterL.data());
        float* targetR = (bus == 1) ? mBus1R.data() : ((bus == 2) ? mBus2R.data() : mMasterR.data());

        float trackPeak = 0.0f;
        for (size_t i = 0; i < n; ++i) {
            float s = mTrackScratch[i];
            float l = s * leftGain;
            float r = s * rightGain;
            float pk = std::max(std::abs(l), std::abs(r));
            if (pk > trackPeak) trackPeak = pk;

            targetL[i] += l;
            targetR[i] += r;
            if (sRev > 0.001f) {
                mSendRevL[i] += l * sRev;
                mSendRevR[i] += r * sRev;
            }
            if (sDel > 0.001f) {
                mSendDelL[i] += l * sDel;
                mSendDelR[i] += r * sDel;
            }
        }
        track.peakMeter.store(std::min(1.0f, trackPeak), std::memory_order_relaxed);
    }

    // 4. Send FX Returns -> Master
    mReverb.processStereo(mSendRevL.data(), mSendRevR.data(), n);
    mDelay.processStereo(mSendDelL.data(), mSendDelR.data(), n);

    const float gBus1 = mBusGain[1].load(std::memory_order_relaxed);
    const float gBus2 = mBusGain[2].load(std::memory_order_relaxed);

    for (size_t i = 0; i < n; ++i) {
        mMasterL[i] += mBus1L[i] * gBus1 + mBus2L[i] * gBus2 + mSendRevL[i] + mSendDelL[i];
        mMasterR[i] += mBus1R[i] * gBus1 + mBus2R[i] * gBus2 + mSendRevR[i] + mSendDelR[i];
    }

    // 5. Master EQ & Master Limiter
    mMasterEqL.process(mMasterL.data(), n);
    mMasterEqR.process(mMasterR.data(), n);

    for (size_t i = 0; i < n; ++i) {
        stereoOut[i * 2] = mMasterL[i];
        stereoOut[i * 2 + 1] = mMasterR[i];
    }
    mMasterLimiter.processStereo(stereoOut, n);
}

oboe::DataCallbackResult AudioEngine::onAudioReady(
    oboe::AudioStream* /*audioStream*/,
    void* audioData,
    int32_t numFrames
) {
    auto* out = static_cast<float*>(audioData);
    if (mExporting.load(std::memory_order_relaxed) || !mPlaying.load(std::memory_order_relaxed)) {
        std::fill(out, out + numFrames * 2, 0.0f);
        return oboe::DataCallbackResult::Continue;
    }

    size_t playhead = mPlayheadFrame.load(std::memory_order_relaxed);
    int32_t remaining = numFrames;
    int32_t offset = 0;

    while (remaining > 0) {
        int32_t chunk = std::min<int32_t>(remaining, static_cast<int32_t>(kMaxBlock));
        renderBlock(playhead + static_cast<size_t>(offset), chunk, out + offset * 2, true);
        offset += chunk;
        remaining -= chunk;
    }

    mPlayheadFrame.store(playhead + static_cast<size_t>(numFrames), std::memory_order_relaxed);

    // Master Telemetry: Peak, RMS, Stereo Correlation
    float peakL = 0.0f, peakR = 0.0f;
    double sumSqL = 0.0, sumSqR = 0.0, dotLR = 0.0;
    for (int32_t i = 0; i < numFrames; ++i) {
        float l = out[i * 2];
        float r = out[i * 2 + 1];
        peakL = std::max(peakL, std::abs(l));
        peakR = std::max(peakR, std::abs(r));
        sumSqL += static_cast<double>(l) * l;
        sumSqR += static_cast<double>(r) * r;
        dotLR += static_cast<double>(l) * r;
    }

    mMasterPeakL.store(std::max(peakL, mMasterPeakL.load(std::memory_order_relaxed) * 0.85f));
    mMasterPeakR.store(std::max(peakR, mMasterPeakR.load(std::memory_order_relaxed) * 0.85f));
    mMasterRmsL.store(std::sqrt(static_cast<float>(sumSqL / std::max(1, numFrames))));
    mMasterRmsR.store(std::sqrt(static_cast<float>(sumSqR / std::max(1, numFrames))));

    double denom = std::sqrt(sumSqL * sumSqR);
    float corr = (denom > 1e-9) ? static_cast<float>(dotLR / denom) : 1.0f;
    mStereoCorr.store(std::clamp(corr, -1.0f, 1.0f));

    return oboe::DataCallbackResult::Continue;
}

bool AudioEngine::exportMixdownWav(const std::string& outputPath) {
    pause();
    size_t maxFrames = static_cast<size_t>(getMaxFrames());
    if (maxFrames == 0) return false;

    mExporting.store(true);
    for (auto& t : mTracks) t.prepareEffects(mSampleRate);
    mReverb.prepare(mSampleRate);
    mDelay.prepare(mSampleRate);
    mMasterEqL.prepare(mSampleRate);
    mMasterEqR.prepare(mSampleRate);
    mMasterLimiter.prepare(mSampleRate);

    // Add 1.5s tail for reverb/delay decay
    size_t totalWithTail = maxFrames + static_cast<size_t>(mSampleRate * 1.5f);
    std::vector<float> stereoMix(totalWithTail * 2, 0.0f);

    constexpr int32_t kBlock = 512;
    size_t pos = 0;
    while (pos < totalWithTail) {
        int32_t chunk = static_cast<int32_t>(std::min<size_t>(kBlock, totalWithTail - pos));
        renderBlock(pos, chunk, stereoMix.data() + pos * 2, false);
        pos += static_cast<size_t>(chunk);
    }

    mExporting.store(false);
    return WavWriter::writeStereo16(outputPath, stereoMix.data(), totalWithTail, mSampleRate);
}

void AudioEngine::onErrorAfterClose(oboe::AudioStream* /*audioStream*/, oboe::Result /*error*/) {
    std::lock_guard<std::mutex> lock(mStreamMutex);
    mOutputStream.reset();
    openOutputStream();
}

} // namespace grand
