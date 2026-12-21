#include <jni.h>
#include "engine/AudioEngine.h"
#include <memory>
#include <string>

static std::unique_ptr<grand::AudioEngine> gEngine;

extern "C" {

JNIEXPORT jboolean JNICALL
Java_com_bestclassicmusic_grandaudiostudio_audio_NativeAudioEngine_nativeStart(JNIEnv*, jobject) {
    if (!gEngine) {
        gEngine = std::make_unique<grand::AudioEngine>();
    }
    return gEngine->start() ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT void JNICALL
Java_com_bestclassicmusic_grandaudiostudio_audio_NativeAudioEngine_nativeStop(JNIEnv*, jobject) {
    if (gEngine) {
        gEngine->stop();
        gEngine.reset();
    }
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
Java_com_bestclassicmusic_grandaudiostudio_audio_NativeAudioEngine_nativeSetTrackGain(JNIEnv*, jobject, jint idx, jfloat gain) {
    if (gEngine) gEngine->setTrackGain(idx, gain);
}

JNIEXPORT void JNICALL
Java_com_bestclassicmusic_grandaudiostudio_audio_NativeAudioEngine_nativeSetTrackPan(JNIEnv*, jobject, jint idx, jfloat pan) {
    if (gEngine) gEngine->setTrackPan(idx, pan);
}

JNIEXPORT void JNICALL
Java_com_bestclassicmusic_grandaudiostudio_audio_NativeAudioEngine_nativeSetTrackMute(JNIEnv*, jobject, jint idx, jboolean mute) {
    if (gEngine) gEngine->setTrackMute(idx, mute == JNI_TRUE);
}

JNIEXPORT void JNICALL
Java_com_bestclassicmusic_grandaudiostudio_audio_NativeAudioEngine_nativeSetTrackSolo(JNIEnv*, jobject, jint idx, jboolean solo) {
    if (gEngine) gEngine->setTrackSolo(idx, solo == JNI_TRUE);
}

JNIEXPORT void JNICALL
Java_com_bestclassicmusic_grandaudiostudio_audio_NativeAudioEngine_nativeSetTrackArmed(JNIEnv*, jobject, jint idx, jboolean armed) {
    if (gEngine) gEngine->setTrackArmed(idx, armed == JNI_TRUE);
}

JNIEXPORT void JNICALL
Java_com_bestclassicmusic_grandaudiostudio_audio_NativeAudioEngine_nativeSetMonitorEnabled(JNIEnv*, jobject, jboolean enabled) {
    if (gEngine) gEngine->setMonitorEnabled(enabled == JNI_TRUE);
}

JNIEXPORT void JNICALL
Java_com_bestclassicmusic_grandaudiostudio_audio_NativeAudioEngine_nativeSetGrandTuneEnabled(JNIEnv*, jobject, jboolean enabled) {
    if (gEngine) gEngine->setGrandTuneEnabled(enabled == JNI_TRUE);
}

JNIEXPORT void JNICALL
Java_com_bestclassicmusic_grandaudiostudio_audio_NativeAudioEngine_nativePollAnalysis(JNIEnv*, jobject) {
    if (gEngine) gEngine->pollAnalysis();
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
Java_com_bestclassicmusic_grandaudiostudio_audio_NativeAudioEngine_nativeGetTrackPeak(JNIEnv*, jobject, jint idx) {
    return gEngine ? gEngine->getTrackPeak(idx) : 0.0f;
}

JNIEXPORT jfloatArray JNICALL
Java_com_bestclassicmusic_grandaudiostudio_audio_NativeAudioEngine_nativeGetTrackWaveform(JNIEnv* env, jobject, jint idx, jint numBins) {
    if (!gEngine || numBins <= 0) return env->NewFloatArray(0);
    auto peaks = gEngine->getTrackWaveform(idx, numBins);
    jfloatArray out = env->NewFloatArray(static_cast<jsize>(peaks.size()));
    if (out && !peaks.empty()) {
        env->SetFloatArrayRegion(out, 0, static_cast<jsize>(peaks.size()), peaks.data());
    }
    return out;
}

JNIEXPORT jfloat JNICALL
Java_com_bestclassicmusic_grandaudiostudio_audio_NativeAudioEngine_nativeGetDetectedPitchHz(JNIEnv*, jobject) {
    return gEngine ? gEngine->getDetectedPitchHz() : 0.0f;
}

JNIEXPORT jint JNICALL
Java_com_bestclassicmusic_grandaudiostudio_audio_NativeAudioEngine_nativeGetDetectedMidiNote(JNIEnv*, jobject) {
    return gEngine ? gEngine->getDetectedMidiNote() : -1;
}

JNIEXPORT jfloat JNICALL
Java_com_bestclassicmusic_grandaudiostudio_audio_NativeAudioEngine_nativeGetCentsDeviation(JNIEnv*, jobject) {
    return gEngine ? gEngine->getCentsDeviation() : 0.0f;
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
