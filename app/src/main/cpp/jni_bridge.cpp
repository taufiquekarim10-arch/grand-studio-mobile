#include <jni.h>
#include "engine/AudioEngine.h"
#include <memory>
#include <sstream>
#include <string>

static std::unique_ptr<grand::AudioEngine> gEngine;

extern "C" {

JNIEXPORT jboolean JNICALL
Java_com_bestclassicmusic_grandaudiostudio_audio_NativeAudioEngine_nativeStart(JNIEnv*, jobject) {
    if (!gEngine) gEngine = std::make_unique<grand::AudioEngine>();
    return gEngine->start() ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT void JNICALL
Java_com_bestclassicmusic_grandaudiostudio_audio_NativeAudioEngine_nativeStop(JNIEnv*, jobject) {
    if (gEngine) { gEngine->stop(); gEngine.reset(); }
}

JNIEXPORT void JNICALL
Java_com_bestclassicmusic_grandaudiostudio_audio_NativeAudioEngine_nativePlay(JNIEnv*, jobject) {
    if (gEngine) gEngine->play();
}

JNIEXPORT void JNICALL
Java_com_bestclassicmusic_grandaudiostudio_audio_NativeAudioEngine_nativePause(JNIEnv*, jobject) {
    if (gEngine) gEngine->pause();
}

JNIEXPORT void JNICALL
Java_com_bestclassicmusic_grandaudiostudio_audio_NativeAudioEngine_nativeStopRewind(JNIEnv*, jobject) {
    if (gEngine) gEngine->stopAndRewind();
}

JNIEXPORT void JNICALL
Java_com_bestclassicmusic_grandaudiostudio_audio_NativeAudioEngine_nativeSeekToFrame(JNIEnv*, jobject, jlong frame) {
    if (gEngine) gEngine->seekToFrame(frame);
}

JNIEXPORT jboolean JNICALL
Java_com_bestclassicmusic_grandaudiostudio_audio_NativeAudioEngine_nativeStartRecording(JNIEnv*, jobject) {
    return (gEngine && gEngine->startRecording()) ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT void JNICALL
Java_com_bestclassicmusic_grandaudiostudio_audio_NativeAudioEngine_nativeStopRecording(JNIEnv*, jobject) {
    if (gEngine) gEngine->stopRecording();
}

JNIEXPORT jint JNICALL
Java_com_bestclassicmusic_grandaudiostudio_audio_NativeAudioEngine_nativeAddTrack(JNIEnv*, jobject) {
    return gEngine ? gEngine->addTrack() : -1;
}

JNIEXPORT void JNICALL
Java_com_bestclassicmusic_grandaudiostudio_audio_NativeAudioEngine_nativeRemoveTrack(JNIEnv*, jobject, jint idx) {
    if (gEngine) gEngine->removeTrack(idx);
}

JNIEXPORT void JNICALL
Java_com_bestclassicmusic_grandaudiostudio_audio_NativeAudioEngine_nativeSetTrackGain(JNIEnv*, jobject, jint idx, jfloat g) {
    if (gEngine) gEngine->setTrackGain(idx, g);
}

JNIEXPORT void JNICALL
Java_com_bestclassicmusic_grandaudiostudio_audio_NativeAudioEngine_nativeSetTrackPan(JNIEnv*, jobject, jint idx, jfloat p) {
    if (gEngine) gEngine->setTrackPan(idx, p);
}

JNIEXPORT void JNICALL
Java_com_bestclassicmusic_grandaudiostudio_audio_NativeAudioEngine_nativeSetTrackMute(JNIEnv*, jobject, jint idx, jboolean m) {
    if (gEngine) gEngine->setTrackMute(idx, m == JNI_TRUE);
}

JNIEXPORT void JNICALL
Java_com_bestclassicmusic_grandaudiostudio_audio_NativeAudioEngine_nativeSetTrackSolo(JNIEnv*, jobject, jint idx, jboolean s) {
    if (gEngine) gEngine->setTrackSolo(idx, s == JNI_TRUE);
}

JNIEXPORT void JNICALL
Java_com_bestclassicmusic_grandaudiostudio_audio_NativeAudioEngine_nativeSetTrackArmed(JNIEnv*, jobject, jint idx, jboolean a) {
    if (gEngine) gEngine->setTrackArmed(idx, a == JNI_TRUE);
}

JNIEXPORT void JNICALL
Java_com_bestclassicmusic_grandaudiostudio_audio_NativeAudioEngine_nativeSetTrackRoute(JNIEnv*, jobject, jint idx, jint busIdx) {
    if (gEngine) gEngine->setTrackRoute(idx, busIdx);
}

JNIEXPORT void JNICALL
Java_com_bestclassicmusic_grandaudiostudio_audio_NativeAudioEngine_nativeSetTrackSends(JNIEnv*, jobject, jint idx, jfloat rev, jfloat del) {
    if (gEngine) {
        gEngine->setTrackSendReverb(idx, rev);
        gEngine->setTrackSendDelay(idx, del);
    }
}

JNIEXPORT jint JNICALL
Java_com_bestclassicmusic_grandaudiostudio_audio_NativeAudioEngine_nativeImportClip(
    JNIEnv* env, jobject, jint trackIdx, jfloatArray samples, jlong startFrame, jstring name
) {
    if (!gEngine || !samples) return -1;
    jsize len = env->GetArrayLength(samples);
    if (len <= 0) return -1;
    jfloat* ptr = env->GetFloatArrayElements(samples, nullptr);
    const char* cName = name ? env->GetStringUTFChars(name, nullptr) : "Audio";
    std::string strName(cName ? cName : "Audio");
    int clipIdx = gEngine->importClipToTrack(trackIdx, ptr, static_cast<size_t>(len), startFrame, strName);
    if (cName) env->ReleaseStringUTFChars(name, cName);
    env->ReleaseFloatArrayElements(samples, ptr, JNI_ABORT);
    return clipIdx;
}

JNIEXPORT jboolean JNICALL
Java_com_bestclassicmusic_grandaudiostudio_audio_NativeAudioEngine_nativeMoveClip(JNIEnv*, jobject, jint tIdx, jint cIdx, jlong startFrame) {
    return (gEngine && gEngine->moveClip(tIdx, cIdx, startFrame)) ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT jboolean JNICALL
Java_com_bestclassicmusic_grandaudiostudio_audio_NativeAudioEngine_nativeTrimClip(
    JNIEnv*, jobject, jint tIdx, jint cIdx, jlong startFrame, jlong trimStart, jlong len
) {
    return (gEngine && gEngine->trimClip(tIdx, cIdx, startFrame, trimStart, len)) ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT jint JNICALL
Java_com_bestclassicmusic_grandaudiostudio_audio_NativeAudioEngine_nativeSplitClip(JNIEnv*, jobject, jint tIdx, jint cIdx, jlong splitFrame) {
    return gEngine ? gEngine->splitClip(tIdx, cIdx, splitFrame) : -1;
}

JNIEXPORT jboolean JNICALL
Java_com_bestclassicmusic_grandaudiostudio_audio_NativeAudioEngine_nativeDeleteClip(JNIEnv*, jobject, jint tIdx, jint cIdx) {
    return (gEngine && gEngine->deleteClip(tIdx, cIdx)) ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT jstring JNICALL
Java_com_bestclassicmusic_grandaudiostudio_audio_NativeAudioEngine_nativeGetTrackClipsMeta(JNIEnv* env, jobject, jint tIdx) {
    if (!gEngine) return env->NewStringUTF("");
    auto list = gEngine->getTrackClips(tIdx);
    std::ostringstream ss;
    for (const auto& c : list) {
        std::string safeName = c.name;
        for (char& ch : safeName) if (ch == '|' || ch == '\n') ch = ' ';
        ss << c.clipIndex << "|" << c.startFrame << "|" << c.trimStartFrame
           << "|" << c.lengthFrames << "|" << c.sourceTotalFrames << "|" << safeName << "\n";
    }
    return env->NewStringUTF(ss.str().c_str());
}

JNIEXPORT jfloatArray JNICALL
Java_com_bestclassicmusic_grandaudiostudio_audio_NativeAudioEngine_nativeGetClipWaveform(JNIEnv* env, jobject, jint tIdx, jint cIdx, jint bins) {
    if (!gEngine || bins <= 0) return env->NewFloatArray(0);
    auto peaks = gEngine->getClipWaveform(tIdx, cIdx, bins);
    jfloatArray out = env->NewFloatArray(static_cast<jsize>(peaks.size()));
    if (out && !peaks.empty()) {
        env->SetFloatArrayRegion(out, 0, static_cast<jsize>(peaks.size()), peaks.data());
    }
    return out;
}

JNIEXPORT void JNICALL
Java_com_bestclassicmusic_grandaudiostudio_audio_NativeAudioEngine_nativeSetTrackNoiseReducer(
    JNIEnv*, jobject, jint idx, jboolean en, jfloat threshDb, jfloat amt
) {
    if (gEngine) gEngine->setTrackNoiseReducer(idx, en == JNI_TRUE, threshDb, amt);
}

JNIEXPORT void JNICALL
Java_com_bestclassicmusic_grandaudiostudio_audio_NativeAudioEngine_nativeSetTrackEq(
    JNIEnv*, jobject, jint idx, jboolean en, jfloat low, jfloat mid, jfloat high
) {
    if (gEngine) gEngine->setTrackEq(idx, en == JNI_TRUE, low, mid, high);
}

JNIEXPORT void JNICALL
Java_com_bestclassicmusic_grandaudiostudio_audio_NativeAudioEngine_nativeSetTrackCompressor(
    JNIEnv*, jobject, jint idx, jboolean en, jfloat thresh, jfloat ratio, jfloat makeup
) {
    if (gEngine) gEngine->setTrackCompressor(idx, en == JNI_TRUE, thresh, ratio, makeup);
}

JNIEXPORT void JNICALL
Java_com_bestclassicmusic_grandaudiostudio_audio_NativeAudioEngine_nativeSetTrackGrandTune(
    JNIEnv*, jobject, jint idx, jboolean en, jboolean autoKey, jint key, jint scale, jfloat speed, jfloat humanize
) {
    if (gEngine) gEngine->setTrackGrandTune(idx, en == JNI_TRUE, autoKey == JNI_TRUE, key, scale, speed, humanize);
}

JNIEXPORT void JNICALL
Java_com_bestclassicmusic_grandaudiostudio_audio_NativeAudioEngine_nativeSetReverbParams(JNIEnv*, jobject, jfloat room, jfloat damp, jfloat wet) {
    if (gEngine) gEngine->setReverbParams(room, damp, wet);
}

JNIEXPORT void JNICALL
Java_com_bestclassicmusic_grandaudiostudio_audio_NativeAudioEngine_nativeSetDelayParams(JNIEnv*, jobject, jfloat timeMs, jfloat fb, jfloat wet) {
    if (gEngine) gEngine->setDelayParams(timeMs, fb, wet);
}

JNIEXPORT void JNICALL
Java_com_bestclassicmusic_grandaudiostudio_audio_NativeAudioEngine_nativeSetSubBusGain(JNIEnv*, jobject, jint busIdx, jfloat gain) {
    if (gEngine) gEngine->setSubBusGain(busIdx, gain);
}

JNIEXPORT void JNICALL
Java_com_bestclassicmusic_grandaudiostudio_audio_NativeAudioEngine_nativeSetMasterEq(JNIEnv*, jobject, jboolean en, jfloat low, jfloat mid, jfloat high) {
    if (gEngine) gEngine->setMasterEq(en == JNI_TRUE, low, mid, high);
}

JNIEXPORT void JNICALL
Java_com_bestclassicmusic_grandaudiostudio_audio_NativeAudioEngine_nativeSetMasterLimiter(JNIEnv*, jobject, jboolean en, jfloat drive, jfloat ceil) {
    if (gEngine) gEngine->setMasterLimiter(en == JNI_TRUE, drive, ceil);
}

JNIEXPORT void JNICALL
Java_com_bestclassicmusic_grandaudiostudio_audio_NativeAudioEngine_nativeSetMonitorEnabled(JNIEnv*, jobject, jboolean en) {
    if (gEngine) gEngine->setMonitorEnabled(en == JNI_TRUE);
}

JNIEXPORT jint JNICALL
Java_com_bestclassicmusic_grandaudiostudio_audio_NativeAudioEngine_nativeGetSampleRate(JNIEnv*, jobject) {
    return gEngine ? gEngine->getSampleRate() : 48000;
}

JNIEXPORT jlong JNICALL
Java_com_bestclassicmusic_grandaudiostudio_audio_NativeAudioEngine_nativeGetPlayheadFrame(JNIEnv*, jobject) {
    return gEngine ? static_cast<jlong>(gEngine->getPlayheadFrame()) : 0L;
}

JNIEXPORT jlong JNICALL
Java_com_bestclassicmusic_grandaudiostudio_audio_NativeAudioEngine_nativeGetMaxFrames(JNIEnv*, jobject) {
    return gEngine ? static_cast<jlong>(gEngine->getMaxFrames()) : 0L;
}

JNIEXPORT jfloat JNICALL
Java_com_bestclassicmusic_grandaudiostudio_audio_NativeAudioEngine_nativeGetMasterPeakL(JNIEnv*, jobject) {
    return gEngine ? gEngine->getMasterPeakL() : 0.0f;
}

JNIEXPORT jfloat JNICALL
Java_com_bestclassicmusic_grandaudiostudio_audio_NativeAudioEngine_nativeGetMasterPeakR(JNIEnv*, jobject) {
    return gEngine ? gEngine->getMasterPeakR() : 0.0f;
}

JNIEXPORT jfloat JNICALL
Java_com_bestclassicmusic_grandaudiostudio_audio_NativeAudioEngine_nativeGetMasterRmsL(JNIEnv*, jobject) {
    return gEngine ? gEngine->getMasterRmsL() : 0.0f;
}

JNIEXPORT jfloat JNICALL
Java_com_bestclassicmusic_grandaudiostudio_audio_NativeAudioEngine_nativeGetMasterRmsR(JNIEnv*, jobject) {
    return gEngine ? gEngine->getMasterRmsR() : 0.0f;
}

JNIEXPORT jfloat JNICALL
Java_com_bestclassicmusic_grandaudiostudio_audio_NativeAudioEngine_nativeGetMasterGrDb(JNIEnv*, jobject) {
    return gEngine ? gEngine->getMasterGrDb() : 0.0f;
}

JNIEXPORT jfloat JNICALL
Java_com_bestclassicmusic_grandaudiostudio_audio_NativeAudioEngine_nativeGetStereoCorrelation(JNIEnv*, jobject) {
    return gEngine ? gEngine->getStereoCorrelation() : 1.0f;
}

JNIEXPORT jfloat JNICALL
Java_com_bestclassicmusic_grandaudiostudio_audio_NativeAudioEngine_nativeGetTrackPeak(JNIEnv*, jobject, jint idx) {
    return gEngine ? gEngine->getTrackPeak(idx) : 0.0f;
}

JNIEXPORT jfloat JNICALL
Java_com_bestclassicmusic_grandaudiostudio_audio_NativeAudioEngine_nativeGetGrandTunePitchHz(JNIEnv*, jobject, jint idx) {
    return gEngine ? gEngine->getGrandTunePitchHz(idx) : 0.0f;
}

JNIEXPORT jint JNICALL
Java_com_bestclassicmusic_grandaudiostudio_audio_NativeAudioEngine_nativeGetGrandTuneDetectedMidi(JNIEnv*, jobject, jint idx) {
    return gEngine ? gEngine->getGrandTuneDetectedMidi(idx) : -1;
}

JNIEXPORT jint JNICALL
Java_com_bestclassicmusic_grandaudiostudio_audio_NativeAudioEngine_nativeGetGrandTuneTargetMidi(JNIEnv*, jobject, jint idx) {
    return gEngine ? gEngine->getGrandTuneTargetMidi(idx) : -1;
}

JNIEXPORT jfloat JNICALL
Java_com_bestclassicmusic_grandaudiostudio_audio_NativeAudioEngine_nativeGetGrandTuneCents(JNIEnv*, jobject, jint idx) {
    return gEngine ? gEngine->getGrandTuneCents(idx) : 0.0f;
}

JNIEXPORT jint JNICALL
Java_com_bestclassicmusic_grandaudiostudio_audio_NativeAudioEngine_nativeGetGrandTuneActiveKey(JNIEnv*, jobject, jint idx) {
    return gEngine ? gEngine->getGrandTuneActiveKey(idx) : 0;
}

JNIEXPORT jint JNICALL
Java_com_bestclassicmusic_grandaudiostudio_audio_NativeAudioEngine_nativeGetGrandTuneActiveScale(JNIEnv*, jobject, jint idx) {
    return gEngine ? gEngine->getGrandTuneActiveScale(idx) : 0;
}

JNIEXPORT jboolean JNICALL
Java_com_bestclassicmusic_grandaudiostudio_audio_NativeAudioEngine_nativeExportWav(JNIEnv* env, jobject, jstring path) {
    if (!gEngine || !path) return JNI_FALSE;
    const char* cPath = env->GetStringUTFChars(path, nullptr);
    std::string strPath(cPath ? cPath : "");
    env->ReleaseStringUTFChars(path, cPath);
    return gEngine->exportMixdownWav(strPath) ? JNI_TRUE : JNI_FALSE;
}

} // extern "C"
