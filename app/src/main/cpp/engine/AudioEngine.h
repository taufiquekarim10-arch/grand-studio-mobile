#pragma once

#include <oboe/Oboe.h>
#include "AudioTrack.h"
#include "SpscRingBuffer.h"
#include "../dsp/GrandTuneModule.h"
#include <array>
#include <atomic>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace grand {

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
    bool startRecording();
    void stopRecording();

    // Track management
    int addTrack();
    void removeTrack(int trackIndex);
    void setTrackGain(int trackIndex, float gain);
    void setTrackPan(int trackIndex, float pan);
    void setTrackMute(int trackIndex, bool muted);
    void setTrackSolo(int trackIndex, bool solo);
    void setTrackArmed(int trackIndex, bool armed);

    // Monitoring & GRAND TUNE
    void setMonitorEnabled(bool enabled);
    void setGrandTuneEnabled(bool enabled);
    void pollAnalysis();

    // Telemetry for UI
    bool isPlaying() const { return mPlaying.load(std::memory_order_relaxed); }
    bool isRecording() const { return mRecording.load(std::memory_order_relaxed); }
    int getSampleRate() const { return mSampleRate; }
    long long getPlayheadFrame() const { return static_cast<long long>(mPlayheadFrame.load(std::memory_order_relaxed)); }
    long long getMaxFrames() const;
    float getMasterPeakL() const { return mMasterPeakL.load(std::memory_order_relaxed); }
    float getMasterPeakR() const { return mMasterPeakR.load(std::memory_order_relaxed); }
    float getTrackPeak(int trackIndex) const;
    std::vector<float> getTrackWaveform(int trackIndex, int numBins) const;

    float getDetectedPitchHz() const { return mGrandTune.getDetectedPitchHz(); }
    int getDetectedMidiNote() const { return mGrandTune.getDetectedMidiNote(); }
    float getCentsDeviation() const { return mGrandTune.getCentsDeviation(); }

    bool exportMixdownWav(const std::string& outputPath);

    // Oboe callbacks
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
    static float softClip(float x);

    std::shared_ptr<oboe::AudioStream> mOutputStream;
    std::shared_ptr<oboe::AudioStream> mInputStream;
    std::mutex mStreamMutex;

    int mSampleRate{48000};
    std::array<AudioTrack, kMaxTracks> mTracks;
    GrandTuneModule mGrandTune;

    std::atomic<bool> mPlaying{false};
    std::atomic<bool> mRecording{false};
    std::atomic<bool> mMonitorEnabled{false};
    std::atomic<size_t> mPlayheadFrame{0};
    std::atomic<size_t> mRecordWriteFrame{0};
    std::atomic<int> mArmedTrackIdx{0};

    std::atomic<float> mMasterPeakL{0.0f};
    std::atomic<float> mMasterPeakR{0.0f};

    SpscRingBuffer<float, 65536> mRecordRing;
    std::array<float, 4096> mMicScratch{};

    std::thread mWriterThread;
    std::atomic<bool> mWriterRunning{false};
};

} // namespace grand
