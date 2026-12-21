package com.bestclassicmusic.grandaudiostudio.audio

object NativeAudioEngine {
    init {
        System.loadLibrary("grandaudio")
    }

    external fun nativeStart(): Boolean
    external fun nativeStop()
    external fun nativePlay()
    external fun nativePause()
    external fun nativeStopRewind()
    external fun nativeSeekToFrame(frame: Long)
    external fun nativeStartRecording(): Boolean
    external fun nativeStopRecording()

    external fun nativeAddTrack(): Int
    external fun nativeRemoveTrack(index: Int)
    external fun nativeSetTrackGain(index: Int, gain: Float)
    external fun nativeSetTrackPan(index: Int, pan: Float)
    external fun nativeSetTrackMute(index: Int, muted: Boolean)
    external fun nativeSetTrackSolo(index: Int, solo: Boolean)
    external fun nativeSetTrackArmed(index: Int, armed: Boolean)
    external fun nativeSetTrackRoute(index: Int, busIdx: Int)
    external fun nativeSetTrackSends(index: Int, reverbLevel: Float, delayLevel: Float)

    external fun nativeImportClip(trackIdx: Int, samples: FloatArray, startFrame: Long, name: String): Int
    external fun nativeMoveClip(trackIdx: Int, clipIdx: Int, startFrame: Long): Boolean
    external fun nativeTrimClip(trackIdx: Int, clipIdx: Int, startFrame: Long, trimStart: Long, length: Long): Boolean
    external fun nativeSplitClip(trackIdx: Int, clipIdx: Int, splitFrame: Long): Int
    external fun nativeDeleteClip(trackIdx: Int, clipIdx: Int): Boolean
    external fun nativeGetTrackClipsMeta(trackIdx: Int): String
    external fun nativeGetClipWaveform(trackIdx: Int, clipIdx: Int, numBins: Int): FloatArray

    external fun nativeSetTrackNoiseReducer(index: Int, enabled: Boolean, threshDb: Float, amount: Float)
    external fun nativeSetTrackEq(index: Int, enabled: Boolean, lowDb: Float, midDb: Float, highDb: Float)
    external fun nativeSetTrackCompressor(index: Int, enabled: Boolean, threshDb: Float, ratio: Float, makeupDb: Float)
    external fun nativeSetTrackGrandTune(
        index: Int, enabled: Boolean, autoKey: Boolean, key: Int, scale: Int, retuneSpeed: Float, humanize: Float
    )

    external fun nativeSetReverbParams(roomSize: Float, damping: Float, wet: Float)
    external fun nativeSetDelayParams(timeMs: Float, feedback: Float, wet: Float)
    external fun nativeSetSubBusGain(busIdx: Int, gain: Float)
    external fun nativeSetMasterEq(enabled: Boolean, lowDb: Float, midDb: Float, highDb: Float)
    external fun nativeSetMasterLimiter(enabled: Boolean, driveDb: Float, ceilingDb: Float)
    external fun nativeSetMonitorEnabled(enabled: Boolean)

    external fun nativeGetSampleRate(): Int
    external fun nativeGetPlayheadFrame(): Long
    external fun nativeGetMaxFrames(): Long
    external fun nativeGetMasterPeakL(): Float
    external fun nativeGetMasterPeakR(): Float
    external fun nativeGetMasterRmsL(): Float
    external fun nativeGetMasterRmsR(): Float
    external fun nativeGetMasterGrDb(): Float
    external fun nativeGetStereoCorrelation(): Float
    external fun nativeGetTrackPeak(index: Int): Float

    external fun nativeGetGrandTunePitchHz(index: Int): Float
    external fun nativeGetGrandTuneDetectedMidi(index: Int): Int
    external fun nativeGetGrandTuneTargetMidi(index: Int): Int
    external fun nativeGetGrandTuneCents(index: Int): Float
    external fun nativeGetGrandTuneActiveKey(index: Int): Int
    external fun nativeGetGrandTuneActiveScale(index: Int): Int

    external fun nativeExportWav(outputPath: String): Boolean
}
