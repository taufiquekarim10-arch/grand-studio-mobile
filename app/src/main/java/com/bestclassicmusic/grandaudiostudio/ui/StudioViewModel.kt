package com.bestclassicmusic.grandaudiostudio.ui

import android.app.Application
import android.content.ContentValues
import android.os.Build
import android.os.Environment
import android.provider.MediaStore
import androidx.compose.ui.graphics.Color
import androidx.lifecycle.AndroidViewModel
import androidx.lifecycle.viewModelScope
import com.bestclassicmusic.grandaudiostudio.audio.NativeAudioEngine
import com.bestclassicmusic.grandaudiostudio.ui.theme.StudioColors
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.delay
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlinx.coroutines.flow.update
import kotlinx.coroutines.isActive
import kotlinx.coroutines.launch
import kotlinx.coroutines.withContext
import java.io.File
import java.text.SimpleDateFormat
import java.util.Date
import java.util.Locale

data class TrackUiState(
    val engineIndex: Int,
    val name: String,
    val color: Color,
    val gain: Float = 0.85f,
    val pan: Float = 0.0f,
    val muted: Boolean = false,
    val solo: Boolean = false,
    val armed: Boolean = false,
    val peak: Float = 0.0f,
    val waveform: List<Float> = emptyList()
)

data class StudioUiState(
    val engineReady: Boolean = false,
    val hasMicPermission: Boolean = false,
    val isPlaying: Boolean = false,
    val isRecording: Boolean = false,
    val monitorEnabled: Boolean = false,
    val grandTuneEnabled: Boolean = true,
    val sampleRate: Int = 48000,
    val playheadSeconds: Double = 0.0,
    val totalDurationSeconds: Double = 0.0,
    val masterPeakL: Float = 0.0f,
    val masterPeakR: Float = 0.0f,
    val detectedHz: Float = 0.0f,
    val detectedNote: String = "--",
    val centsDeviation: Float = 0.0f,
    val statusMessage: String? = null,
    val tracks: List<TrackUiState> = emptyList()
)

class StudioViewModel(application: Application) : AndroidViewModel(application) {

    private val _uiState = MutableStateFlow(StudioUiState())
    val uiState: StateFlow<StudioUiState> = _uiState.asStateFlow()

    private var trackCounter = 2

    init {
        val started = NativeAudioEngine.nativeStart()
        val sr = NativeAudioEngine.nativeGetSampleRate()
        val initialTracks = listOf(
            TrackUiState(
                engineIndex = 0,
                name = "Vocal / Mic 1",
                color = StudioColors.TrackPalette[0],
                armed = true
            ),
            TrackUiState(
                engineIndex = 1,
                name = "Track 2",
                color = StudioColors.TrackPalette[1],
                armed = false
            )
        )
        _uiState.update {
            it.copy(
                engineReady = started,
                sampleRate = sr,
                tracks = initialTracks,
                statusMessage = if (started) "Audio Engine tayari (${sr}Hz)" else "Imeshindwa kuanzisha Audio Engine"
            )
        }
        startTelemetryLoop()
    }

    fun onPermissionResult(granted: Boolean) {
        _uiState.update { it.copy(hasMicPermission = granted) }
    }

    fun togglePlayPause() {
        val state = _uiState.value
        if (state.isPlaying) {
            NativeAudioEngine.nativePause()
            _uiState.update { it.copy(isPlaying = false, isRecording = false) }
        } else {
            NativeAudioEngine.nativePlay()
            _uiState.update { it.copy(isPlaying = true) }
        }
    }

    fun stopAndRewind() {
        NativeAudioEngine.nativeStopRewind()
        _uiState.update {
            it.copy(
                isPlaying = false,
                isRecording = false,
                playheadSeconds = 0.0,
                masterPeakL = 0f,
                masterPeakR = 0f
            )
        }
    }

    fun toggleRecord() {
        val state = _uiState.value
        if (!state.hasMicPermission) {
            _uiState.update { it.copy(statusMessage = "Ruhusu Microphone kwanza ili urekodi.") }
            return
        }
        if (state.isRecording) {
            NativeAudioEngine.nativeStopRecording()
            _uiState.update { it.copy(isRecording = false, statusMessage = "Kurekodi kumesimama.") }
        } else {
            if (state.tracks.none { it.armed }) {
                _uiState.update { it.copy(statusMessage = "Washa 'R' (Arm) kwenye track unayotaka kurekodi.") }
                return
            }
            val ok = NativeAudioEngine.nativeStartRecording()
            if (ok) {
                _uiState.update { it.copy(isRecording = true, isPlaying = true, statusMessage = "Inarekodi...") }
            } else {
                _uiState.update { it.copy(statusMessage = "Imeshindwa kufungua Microphone.") }
            }
        }
    }

    fun toggleMonitor() {
        val next = !_uiState.value.monitorEnabled
        NativeAudioEngine.nativeSetMonitorEnabled(next)
        _uiState.update {
            it.copy(
                monitorEnabled = next,
                statusMessage = if (next) "Headphone Monitor ON (tumia earphones kuepuka mwangwi)" else "Headphone Monitor OFF"
            )
        }
    }

    fun toggleGrandTune() {
        val next = !_uiState.value.grandTuneEnabled
        NativeAudioEngine.nativeSetGrandTuneEnabled(next)
        _uiState.update { it.copy(grandTuneEnabled = next) }
    }

    fun addTrack() {
        val idx = NativeAudioEngine.nativeAddTrack()
        if (idx < 0) {
            _uiState.update { it.copy(statusMessage = "Kiwango cha juu ni Tracks 16.") }
            return
        }
        trackCounter += 1
        val color = StudioColors.TrackPalette[(trackCounter - 1) % StudioColors.TrackPalette.size]
        val newTrack = TrackUiState(
            engineIndex = idx,
            name = "Track $trackCounter",
            color = color
        )
        _uiState.update { it.copy(tracks = it.tracks + newTrack) }
    }

    fun removeTrack(engineIndex: Int) {
        if (_uiState.value.tracks.size <= 1) {
            _uiState.update { it.copy(statusMessage = "Lazima ibaki angalau Track 1.") }
            return
        }
        NativeAudioEngine.nativeRemoveTrack(engineIndex)
        _uiState.update { state ->
            state.copy(tracks = state.tracks.filterNot { it.engineIndex == engineIndex })
        }
    }

    fun setTrackGain(engineIndex: Int, gain: Float) {
        NativeAudioEngine.nativeSetTrackGain(engineIndex, gain)
        updateTrack(engineIndex) { it.copy(gain = gain) }
    }

    fun setTrackPan(engineIndex: Int, pan: Float) {
        NativeAudioEngine.nativeSetTrackPan(engineIndex, pan)
        updateTrack(engineIndex) { it.copy(pan = pan) }
    }

    fun toggleTrackMute(engineIndex: Int) {
        val current = _uiState.value.tracks.find { it.engineIndex == engineIndex } ?: return
        val next = !current.muted
        NativeAudioEngine.nativeSetTrackMute(engineIndex, next)
        updateTrack(engineIndex) { it.copy(muted = next) }
    }

    fun toggleTrackSolo(engineIndex: Int) {
        val current = _uiState.value.tracks.find { it.engineIndex == engineIndex } ?: return
        val next = !current.solo
        NativeAudioEngine.nativeSetTrackSolo(engineIndex, next)
        updateTrack(engineIndex) { it.copy(solo = next) }
    }

    fun toggleTrackArmed(engineIndex: Int) {
        val current = _uiState.value.tracks.find { it.engineIndex == engineIndex } ?: return
        val next = !current.armed
        NativeAudioEngine.nativeSetTrackArmed(engineIndex, next)
        _uiState.update { state ->
            state.copy(tracks = state.tracks.map {
                if (it.engineIndex == engineIndex) it.copy(armed = next)
                else if (next) it.copy(armed = false)
                else it
            })
        }
    }

    fun clearStatusMessage() {
        _uiState.update { it.copy(statusMessage = null) }
    }

    fun exportWav() {
        viewModelScope.launch {
            val totalFrames = NativeAudioEngine.nativeGetMaxFrames()
            if (totalFrames <= 0L) {
                _uiState.update { it.copy(statusMessage = "Hakuna sauti iliyorekodiwa bado.") }
                return@launch
            }
            _uiState.update { it.copy(statusMessage = "Inahifadhi WAV...") }

            val resultMsg = withContext(Dispatchers.IO) {
                val app = getApplication<Application>()
                val stamp = SimpleDateFormat("yyyyMMdd_HHmmss", Locale.US).format(Date())
                val fileName = "GrandAudioStudio_$stamp.wav"
                val tempFile = File(app.cacheDir, fileName)

                val ok = NativeAudioEngine.nativeExportWav(tempFile.absolutePath)
                if (!ok || !tempFile.exists()) {
                    return@withContext "Imeshindwa kutengeneza WAV."
                }

                if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.Q) {
                    val values = ContentValues().apply {
                        put(MediaStore.Audio.Media.DISPLAY_NAME, fileName)
                        put(MediaStore.Audio.Media.MIME_TYPE, "audio/wav")
                        put(MediaStore.Audio.Media.RELATIVE_PATH, "${Environment.DIRECTORY_MUSIC}/GrandAudioStudio")
                        put(MediaStore.Audio.Media.IS_PENDING, 1)
                    }
                    val resolver = app.contentResolver
                    val uri = resolver.insert(MediaStore.Audio.Media.EXTERNAL_CONTENT_URI, values)
                    if (uri != null) {
                        resolver.openOutputStream(uri)?.use { out ->
                            tempFile.inputStream().use { input -> input.copyTo(out) }
                        }
                        values.clear()
                        values.put(MediaStore.Audio.Media.IS_PENDING, 0)
                        resolver.update(uri, values, null, null)
                        tempFile.delete()
                        "Imehifadhiwa: Music/GrandAudioStudio/$fileName"
                    } else {
                        "Imeshindwa kuhifadhi kwenye MediaStore."
                    }
                } else {
                    val dir = File(app.getExternalFilesDir(Environment.DIRECTORY_MUSIC), "GrandAudioStudio")
                    dir.mkdirs()
                    val dest = File(dir, fileName)
                    tempFile.copyTo(dest, overwrite = true)
                    tempFile.delete()
                    "Imehifadhiwa: ${dest.absolutePath}"
                }
            }
            _uiState.update { it.copy(statusMessage = resultMsg) }
        }
    }

    private fun updateTrack(engineIndex: Int, transform: (TrackUiState) -> TrackUiState) {
        _uiState.update { state ->
            state.copy(tracks = state.tracks.map {
                if (it.engineIndex == engineIndex) transform(it) else it
            })
        }
    }

    private fun startTelemetryLoop() {
        viewModelScope.launch(Dispatchers.Default) {
            var tick = 0
            while (isActive) {
                NativeAudioEngine.nativePollAnalysis()
                val current = _uiState.value
                val sr = current.sampleRate.coerceAtLeast(1)
                val playhead = NativeAudioEngine.nativeGetPlayheadFrame()
                val maxF = NativeAudioEngine.nativeGetMaxFrames()
                val peakL = NativeAudioEngine.nativeGetMasterPeakL()
                val peakR = NativeAudioEngine.nativeGetMasterPeakR()
                val hz = NativeAudioEngine.nativeGetDetectedPitchHz()
                val midi = NativeAudioEngine.nativeGetDetectedMidiNote()
                val cents = NativeAudioEngine.nativeGetCentsDeviation()

                val refreshWave = (tick % 4 == 0)
                val updatedTracks = current.tracks.map { t ->
                    val pk = NativeAudioEngine.nativeGetTrackPeak(t.engineIndex)
                    val wf = if (refreshWave) {
                        NativeAudioEngine.nativeGetTrackWaveform(t.engineIndex, 72).toList()
                    } else t.waveform
                    t.copy(peak = pk, waveform = wf)
                }

                _uiState.update {
                    it.copy(
                        playheadSeconds = playhead.toDouble() / sr,
                        totalDurationSeconds = maxF.toDouble() / sr,
                        masterPeakL = peakL,
                        masterPeakR = peakR,
                        detectedHz = hz,
                        detectedNote = midiToNoteName(midi),
                        centsDeviation = cents,
                        tracks = updatedTracks
                    )
                }
                tick++
                delay(33L)
            }
        }
    }

    private fun midiToNoteName(midi: Int): String {
        if (midi < 0 || midi > 127) return "--"
        val names = arrayOf("C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B")
        val octave = (midi / 12) - 1
        return "${names[midi % 12]}$octave"
    }

    override fun onCleared() {
        super.onCleared()
        NativeAudioEngine.nativeStop()
    }
}
