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
    external fun nativeStartRecording(): Boolean
    external fun nativeStopRecording()

    external fun nativeAddTrack(): Int
    external fun nativeRemoveTrack(index: Int)
    external fun nativeSetTrackGain(index: Int, gain: Float)
    external fun nativeSetTrackPan(index: Int, pan: Float)
    external fun nativeSetTrackMute(index: Int, muted: Boolean)
    external fun nativeSetTrackSolo(index: Int, solo: Boolean)
    external fun nativeSetTrackArmed(index: Int, armed: Boolean)

    external fun nativeSetMonitorEnabled(enabled: Boolean)
    external fun nativeSetGrandTuneEnabled(enabled: Boolean)
    external fun nativePollAnalysis()

    external fun nativeGetSampleRate(): Int
    external fun nativeGetPlayheadFrame(): Long
    external fun nativeGetMaxFrames(): Long
    external fun nativeGetMasterPeakL(): Float
    external fun nativeGetMasterPeakR(): Float
    external fun nativeGetTrackPeak(index: Int): Float
    external fun nativeGetTrackWaveform(index: Int, numBins: Int): FloatArray

    external fun nativeGetDetectedPitchHz(): Float
    external fun nativeGetDetectedMidiNote(): Int
    external fun nativeGetCentsDeviation(): Float

    external fun nativeExportWav(outputPath: String): Boolean
}
