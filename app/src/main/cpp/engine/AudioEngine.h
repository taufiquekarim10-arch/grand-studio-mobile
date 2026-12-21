#pragma once

#include <oboe/Oboe.h>
#include "AudioTrack.h"
#include "SpscRingBuffer.h"
#include "../dsp/Effects.h"
#include <array>
#include <atomic>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace grand {

struct ClipInfo {
    int clipIndex;
    long long startFrame;
    long long trimStartFrame;
    long long lengthFrames;
    long long sourceTotalFrames;
    std::string name;
};

class AudioEngine : public oboe::AudioStreamDataCallback,
                    public oboe::AudioStreamErrorCallback {
public:
    static constexpr int kMaxTracks = 16;

    AudioEngine();
    ~AudioEngine() override;

    bool start();
    void stop();

    // Transport
    void play();
    void pause();
    void stopAndRewind();
    void seekToFrame(long long frame);
    bool startRecording();
    void stopRecording();

    // Tracks
    int addTrack();
    void removeTrack(int trackIndex);
    void setTrackGain(int trackIndex, float gain);
    void setTrackPan(int trackIndex, float pan);
    void setTrackMute(int trackIndex, bool muted);
    void setTrackSolo(int trackIndex, bool solo);
    void setTrackArmed(int trackIndex, bool armed);
    void setTrackRoute(int trackIndex, int busIdx);
    void setTrackSendReverb(int trackIndex, float level);
    void setTrackSendDelay(int trackIndex, float level);

    // Clip Editing & Audio Import
    int importClipToTrack(int trackIndex, const float* samples, size_t count, long long startFrame, const std::string& name);
    bool moveClip(int trackIndex, int clipIndex, long long newStartFrame);
    bool trimClip(int trackIndex, int clipIndex, long long newStartFrame, long long newTrimStart, long long newLength);
    int splitClip(int trackIndex, int clipIndex, long long splitFrame);
    bool deleteClip(int trackIndex, int clipIndex);
    std::vector<ClipInfo> getTrackClips(int trackIndex);
    std::vector<float> getClipWaveform(int trackIndex, int clipIndex, int numBins) const;

    // Insert FX per track
    void setTrackNoiseReducer(int trackIndex, bool enabled, float threshDb, float amount);
    void setTrackEq(int trackIndex, bool enabled, float lowDb, float midDb, float highDb);
    void setTrackCompressor(int trackIndex, bool enabled, float threshDb, float ratio, float makeupDb);
    void setTrackGrandTune(int trackIndex, bool enabled, bool autoKey, int key, int scale, float retuneSpeed, float humanize);

    // Send FX & Bus Routing
    void setReverbParams(float roomSize, float damping, float wet);
    void setDelayParams(float timeMs, float feedback, float wet);
    void setSubBusGain(int busIdx, float gain);

    // Mastering Section
    void setMasterEq(bool enabled, float lowDb, float midDb, float highDb);
    void setMasterLimiter(bool enabled, float driveDb, float ceilingDb);

    // Monitoring
    void setMonitorEnabled(bool enabled) { mMonitorEnabled.store(enabled, std::memory_order_relaxed); }

    // Telemetry
    int getSampleRate() const { return mSampleRate; }
    long long getPlayheadFrame() const { return static_cast<long long>(mPlayheadFrame.load(std::memory_order_relaxed)); }
    long long getMaxFrames() const;
    float getMasterPeakL() const { return mMasterPeakL.load(std::memory_order_relaxed); }
    float getMasterPeakR() const { return mMasterPeakR.load(std::memory_order_relaxed); }
    float getMasterRmsL() const { return mMasterRmsL.load(std::memory_order_relaxed); }
    float getMasterRmsR() const { return mMasterRmsR.load(std::memory_order_relaxed); }
    float getMasterGrDb() const { return mMasterLimiter.getGainReductionDb(); }
    float getStereoCorrelation() const { return mStereoCorr.load(std::memory_order_relaxed); }
    float getTrackPeak(int trackIndex) const;

    // GRAND TUNE Telemetry (from selected/armed track)
    float getGrandTunePitchHz(int trackIndex) const;
    int getGrandTuneDetectedMidi(int trackIndex) const;
    int getGrandTuneTargetMidi(int trackIndex) const;
    float getGrandTuneCents(int trackIndex) const;
    int getGrandTuneActiveKey(int trackIndex) const;
    int getGrandTuneActiveScale(int trackIndex) const;

    bool exportMixdownWav(const std::string& outputPath);

    oboe::DataCallbackResult onAudioReady(
        oboe::AudioStream* audioStream,
        void* audioData,
        int32_t numFrames
    ) override;
    void onErrorAfterClose(oboe::AudioStream* audioStream, oboe::Result error) override;

private:
    bool openOutputStream();
    bool openInputStream();
    void closeInputStream();
    void writerLoop();
    void renderBlock(size_t startFrame, int32_t numFrames, float* stereoOut, bool includeLiveMic);

    std::shared_ptr<oboe::AudioStream> mOutputStream;
    std::shared_ptr<oboe::AudioStream> mInputStream;
    std::mutex mStreamMutex;
    std::mutex mEditMutex;

    int mSampleRate{48000};
    std::array<AudioTrack, kMaxTracks> mTracks;
    std::vector<std::unique_ptr<ChunkedAudioBuffer>> mBufferPool;

    // Send FX & Sub-buses
    StereoReverbEffect mReverb;
    StereoDelayEffect mDelay;
    std::array<std::atomic<float>, 3> mBusGain{}; // 0=unused(1.0), 1=Vocal, 2=Beat

    // Master FX
    ThreeBandEq mMasterEqL, mMasterEqR;
    LimiterEffect mMasterLimiter;

    // Scratch buffers for audio thread (fixed size, zero allocation)
    static constexpr size_t kMaxBlock = 4096;
    std::array<float, kMaxBlock> mTrackScratch{};
    std::array<float, kMaxBlock> mMicScratch{};
    std::array<float, kMaxBlock> mSendRevL{}, mSendRevR{};
    std::array<float, kMaxBlock> mSendDelL{}, mSendDelR{};
    std::array<float, kMaxBlock> mBus1L{}, mBus1R{};
    std::array<float, kMaxBlock> mBus2L{}, mBus2R{};
    std::array<float, kMaxBlock> mMasterL{}, mMasterR{};

    std::atomic<bool> mPlaying{false};
    std::atomic<bool> mRecording{false};
    std::atomic<bool> mExporting{false};
    std::atomic<bool> mMonitorEnabled{false};
    std::atomic<size_t> mPlayheadFrame{0};

    std::atomic<int> mRecordTrackIdx{-1};
    std::atomic<int> mRecordClipIdx{-1};
    std::atomic<size_t> mRecordBufWriteIdx{0};

    std::atomic<float> mMasterPeakL{0.0f}, mMasterPeakR{0.0f};
    std::atomic<float> mMasterRmsL{0.0f}, mMasterRmsR{0.0f};
    std::atomic<float> mStereoCorr{1.0f};

    SpscRingBuffer<float, 65536> mRecordRing;
    std::thread mWriterThread;
    std::atomic<bool> mWriterRunning{false};
};

} // namespace grand
