package com.bestclassicmusic.grandaudiostudio.ui

import android.app.Application
import android.content.ContentValues
import android.net.Uri
import android.os.Build
import android.os.Environment
import android.provider.MediaStore
import androidx.compose.ui.graphics.Color
import androidx.lifecycle.AndroidViewModel
import androidx.lifecycle.viewModelScope
import com.bestclassicmusic.grandaudiostudio.audio.AudioImporter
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

enum class StudioTab { TIMELINE, MIXER, FX_TUNE, MASTER }

data class ClipUiState(
    val clipIndex: Int,
    val startFrame: Long,
    val trimStartFrame: Long,
    val lengthFrames: Long,
    val sourceTotalFrames: Long,
    val name: String,
    val waveform: List<Float> = emptyList()
)

data class GrandTuneSettings(
    val enabled: Boolean = false,
    val autoKey: Boolean = true,
    val manualKey: Int = 0,
    val manualScale: Int = 0, // 0=Major, 1=Minor, 2=Chromatic, 3=Pentatonic
    val retuneSpeed: Float = 0.75f,
    val humanize: Float = 0.25f
)

data class TrackFxSettings(
    val nrEnabled: Boolean = false,
    val nrThreshDb: Float = -46f,
    val nrAmount: Float = 0.75f,
    val eqEnabled: Boolean = false,
    val eqLowDb: Float = 0f,
    val eqMidDb: Float = 0f,
    val eqHighDb: Float = 0f,
    val compEnabled: Boolean = false,
    val compThreshDb: Float = -18f,
    val compRatio: Float = 4f,
    val compMakeupDb: Float = 2f,
    val grandTune: GrandTuneSettings = GrandTuneSettings()
)

data class TrackUiState(
    val engineIndex: Int,
    val name: String,
    val color: Color,
    val gain: Float = 0.85f,
    val pan: Float = 0.0f,
    val muted: Boolean = false,
    val solo: Boolean = false,
    val armed: Boolean = false,
    val routeBus: Int = 0, // 0=Master, 1=Vocal Bus, 2=Beat Bus
    val sendReverb: Float = 0.0f,
    val sendDelay: Float = 0.0f,
    val peak: Float = 0.0f,
    val fx: TrackFxSettings = TrackFxSettings(),
    val clips: List<ClipUiState> = emptyList()
)

data class MasterSettings(
    val eqEnabled: Boolean = false,
    val eqLowDb: Float = 0f,
    val eqMidDb: Float = 0f,
    val eqHighDb: Float = 0f,
    val limiterEnabled: Boolean = true,
    val driveDb: Float = 0f,
    val ceilingDb: Float = -0.5f
)

data class StudioUiState(
    val activeTab: StudioTab = StudioTab.TIMELINE,
    val engineReady: Boolean = false,
    val hasMicPermission: Boolean = false,
    val isPlaying: Boolean = false,
    val isRecording: Boolean = false,
    val monitorEnabled: Boolean = false,
    val sampleRate: Int = 48000,
    val playheadFrame: Long = 0L,
    val maxFrames: Long = 0L,
    val selectedTrackIdx: Int = 0,
    val selectedClipIdx: Int? = null,
    val masterPeakL: Float = 0f,
    val masterPeakR: Float = 0f,
    val masterRmsL: Float = 0f,
    val masterRmsR: Float = 0f,
    val masterGrDb: Float = 0f,
    val stereoCorr: Float = 1f,
    val vocalBusGain: Float = 1f,
    val beatBusGain: Float = 1f,
    val reverbRoom: Float = 0.65f,
    val reverbDamp: Float = 0.45f,
    val reverbWet: Float = 0.8f,
    val delayTimeMs: Float = 320f,
    val delayFeedback: Float = 0.38f,
    val delayWet: Float = 0.8f,
    val master: MasterSettings = MasterSettings(),
    val gtPitchHz: Float = 0f,
    val gtDetectedNote: String = "--",
    val gtTargetNote: String = "--",
    val gtCents: Float = 0f,
    val gtActiveKey: Int = 0,
    val gtActiveScale: Int = 0,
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
                armed = true,
                routeBus = 1
            ),
            TrackUiState(
                engineIndex = 1,
                name = "Beat / Inst 2",
                color = StudioColors.TrackPalette[1],
                armed = false,
                routeBus = 2
            )
        )
        _uiState.update {
            it.copy(
                engineReady = started,
                sampleRate = sr,
                tracks = initialTracks,
                statusMessage = if (started) "GRAND AUDIO STUDIO tayari (${sr}Hz)" else "Imeshindwa kuanzisha Audio Engine"
            )
        }
        startTelemetryLoop()
    }

    fun setTab(tab: StudioTab) = _uiState.update { it.copy(activeTab = tab) }
    fun selectTrack(engineIdx: Int) = _uiState.update { it.copy(selectedTrackIdx = engineIdx, selectedClipIdx = null) }
    fun selectClip(trackIdx: Int, clipIdx: Int?) = _uiState.update { it.copy(selectedTrackIdx = trackIdx, selectedClipIdx = clipIdx) }
    fun onPermissionResult(granted: Boolean) = _uiState.update { it.copy(hasMicPermission = granted) }
    fun clearStatusMessage() = _uiState.update { it.copy(statusMessage = null) }

    fun togglePlayPause() {
        if (_uiState.value.isPlaying) {
            NativeAudioEngine.nativePause()
            _uiState.update { it.copy(isPlaying = false, isRecording = false) }
        } else {
            NativeAudioEngine.nativePlay()
            _uiState.update { it.copy(isPlaying = true) }
        }
    }

    fun stopAndRewind() {
        NativeAudioEngine.nativeStopRewind()
        _uiState.update { it.copy(isPlaying = false, isRecording = false, playheadFrame = 0L) }
    }

    fun seekToSeconds(sec: Double) {
        val sr = _uiState.value.sampleRate.coerceAtLeast(1)
        val frame = (sec * sr).toLong().coerceAtLeast(0L)
        NativeAudioEngine.nativeSeekToFrame(frame)
        _uiState.update { it.copy(playheadFrame = frame) }
    }

    fun toggleRecord() {
        val state = _uiState.value
        if (!state.hasMicPermission) {
            _uiState.update { it.copy(statusMessage = "Ruhusu Microphone kwanza.") }
            return
        }
        if (state.isRecording) {
            NativeAudioEngine.nativeStopRecording()
            _uiState.update { it.copy(isRecording = false, statusMessage = "Kurekodi kumesimama.") }
        } else {
            if (state.tracks.none { it.armed }) {
                _uiState.update { it.copy(statusMessage = "Washa 'R' (Arm) kwenye track ya kurekodi.") }
                return
            }
            if (NativeAudioEngine.nativeStartRecording()) {
                _uiState.update { it.copy(isRecording = true, isPlaying = true, statusMessage = "Inarekodi sauti...") }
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
                statusMessage = if (next) "Monitor ON (tumia earphones kuepuka mwangwi)" else "Monitor OFF"
            )
        }
    }

    fun addTrack() {
        val idx = NativeAudioEngine.nativeAddTrack()
        if (idx < 0) {
            _uiState.update { it.copy(statusMessage = "Kiwango cha juu ni Tracks 16.") }
            return
        }
        trackCounter += 1
        val color = StudioColors.TrackPalette[(trackCounter - 1) % StudioColors.TrackPalette.size]
        val newTrack = TrackUiState(engineIndex = idx, name = "Track $trackCounter", color = color)
        _uiState.update { it.copy(tracks = it.tracks + newTrack, selectedTrackIdx = idx) }
    }

    fun removeTrack(engineIndex: Int) {
        if (_uiState.value.tracks.size <= 1) {
            _uiState.update { it.copy(statusMessage = "Lazima ibaki angalau Track 1.") }
            return
        }
        NativeAudioEngine.nativeRemoveTrack(engineIndex)
        _uiState.update { s ->
            val rem = s.tracks.filterNot { it.engineIndex == engineIndex }
            s.copy(
                tracks = rem,
                selectedTrackIdx = if (s.selectedTrackIdx == engineIndex) rem.first().engineIndex else s.selectedTrackIdx,
                selectedClipIdx = null
            )
        }
    }

    fun setTrackGain(idx: Int, gain: Float) {
        NativeAudioEngine.nativeSetTrackGain(idx, gain)
        updateTrack(idx) { it.copy(gain = gain) }
    }

    fun setTrackPan(idx: Int, pan: Float) {
        NativeAudioEngine.nativeSetTrackPan(idx, pan)
        updateTrack(idx) { it.copy(pan = pan) }
    }

    fun toggleTrackMute(idx: Int) {
        val t = _uiState.value.tracks.find { it.engineIndex == idx } ?: return
        val next = !t.muted
        NativeAudioEngine.nativeSetTrackMute(idx, next)
        updateTrack(idx) { it.copy(muted = next) }
    }

    fun toggleTrackSolo(idx: Int) {
        val t = _uiState.value.tracks.find { it.engineIndex == idx } ?: return
        val next = !t.solo
        NativeAudioEngine.nativeSetTrackSolo(idx, next)
        updateTrack(idx) { it.copy(solo = next) }
    }

    fun toggleTrackArmed(idx: Int) {
        val t = _uiState.value.tracks.find { it.engineIndex == idx } ?: return
        val next = !t.armed
        NativeAudioEngine.nativeSetTrackArmed(idx, next)
        _uiState.update { s ->
            s.copy(tracks = s.tracks.map {
                if (it.engineIndex == idx) it.copy(armed = next)
                else if (next) it.copy(armed = false)
                else it
            })
        }
    }

    fun cycleTrackRoute(idx: Int) {
        val t = _uiState.value.tracks.find { it.engineIndex == idx } ?: return
        val nextBus = (t.routeBus + 1) % 3
        NativeAudioEngine.nativeSetTrackRoute(idx, nextBus)
        updateTrack(idx) { it.copy(routeBus = nextBus) }
    }

    fun setTrackSends(idx: Int, reverb: Float, delay: Float) {
        NativeAudioEngine.nativeSetTrackSends(idx, reverb, delay)
        updateTrack(idx) { it.copy(sendReverb = reverb, sendDelay = delay) }
    }

    // Audio Import & Clip Editing
    fun importAudioFile(uri: Uri) {
        val targetTrack = _uiState.value.selectedTrackIdx
        val sr = _uiState.value.sampleRate
        val startAt = _uiState.value.playheadFrame
        _uiState.update { it.copy(statusMessage = "Inaingiza audio file...") }

        viewModelScope.launch(Dispatchers.IO) {
            val decoded = AudioImporter.decodeToMonoFloat(getApplication(), uri, sr)
            if (decoded == null) {
                _uiState.update { it.copy(statusMessage = "Imeshindwa kusoma audio file hilo.") }
                return@launch
            }
            val clipIdx = NativeAudioEngine.nativeImportClip(targetTrack, decoded.samples, startAt, decoded.displayName)
            if (clipIdx >= 0) {
                _uiState.update {
                    it.copy(
                        selectedClipIdx = clipIdx,
                        statusMessage = "Imeingizwa: ${decoded.displayName}"
                    )
                }
            } else {
                _uiState.update { it.copy(statusMessage = "Imeshindwa kuongeza clip (track imejaa).") }
            }
        }
    }

    fun moveSelectedClip(deltaSeconds: Double) {
        val s = _uiState.value
        val tIdx = s.selectedTrackIdx
        val cIdx = s.selectedClipIdx ?: return
        val clip = s.tracks.find { it.engineIndex == tIdx }?.clips?.find { it.clipIndex == cIdx } ?: return
        val deltaFrames = (deltaSeconds * s.sampleRate).toLong()
        val newStart = (clip.startFrame + deltaFrames).coerceAtLeast(0L)
        NativeAudioEngine.nativeMoveClip(tIdx, cIdx, newStart)
    }

    fun trimSelectedClipStart(deltaSeconds: Double) {
        val s = _uiState.value
        val tIdx = s.selectedTrackIdx
        val cIdx = s.selectedClipIdx ?: return
        val clip = s.tracks.find { it.engineIndex == tIdx }?.clips?.find { it.clipIndex == cIdx } ?: return
        val delta = (deltaSeconds * s.sampleRate).toLong()
        val minDelta = -clip.trimStartFrame.coerceAtMost(clip.startFrame)
        val maxDelta = clip.lengthFrames - (s.sampleRate / 10L)
        val clamped = delta.coerceIn(minDelta.coerceAtMost(maxDelta), maxDelta)
        NativeAudioEngine.nativeTrimClip(
            tIdx, cIdx,
            clip.startFrame + clamped,
            clip.trimStartFrame + clamped,
            clip.lengthFrames - clamped
        )
    }

    fun trimSelectedClipEnd(deltaSeconds: Double) {
        val s = _uiState.value
        val tIdx = s.selectedTrackIdx
        val cIdx = s.selectedClipIdx ?: return
        val clip = s.tracks.find { it.engineIndex == tIdx }?.clips?.find { it.clipIndex == cIdx } ?: return
        val delta = (deltaSeconds * s.sampleRate).toLong()
        val maxLen = (clip.sourceTotalFrames - clip.trimStartFrame).coerceAtLeast(1L)
        val minLen = (s.sampleRate / 10L).coerceAtMost(maxLen)
        val newLen = (clip.lengthFrames + delta).coerceIn(minLen, maxLen)
        NativeAudioEngine.nativeTrimClip(tIdx, cIdx, clip.startFrame, clip.trimStartFrame, newLen)
    }

    fun splitSelectedClipAtPlayhead() {
        val s = _uiState.value
        val tIdx = s.selectedTrackIdx
        val cIdx = s.selectedClipIdx ?: return
        val newClip = NativeAudioEngine.nativeSplitClip(tIdx, cIdx, s.playheadFrame)
        if (newClip >= 0) {
            _uiState.update { it.copy(statusMessage = "Clip imegawanywa sehemu 2!") }
        } else {
            _uiState.update { it.copy(statusMessage = "Weka playhead katikati ya clip ili kugawanya.") }
        }
    }

    fun deleteSelectedClip() {
        val s = _uiState.value
        val tIdx = s.selectedTrackIdx
        val cIdx = s.selectedClipIdx ?: return
        if (NativeAudioEngine.nativeDeleteClip(tIdx, cIdx)) {
            _uiState.update { it.copy(selectedClipIdx = null, statusMessage = "Clip imefutwa.") }
        }
    }

    // Track Insert FX
    fun updateTrackNoiseReducer(idx: Int, enabled: Boolean, threshDb: Float, amount: Float) {
        NativeAudioEngine.nativeSetTrackNoiseReducer(idx, enabled, threshDb, amount)
        updateTrack(idx) { it.copy(fx = it.fx.copy(nrEnabled = enabled, nrThreshDb = threshDb, nrAmount = amount)) }
    }

    fun updateTrackEq(idx: Int, enabled: Boolean, low: Float, mid: Float, high: Float) {
        NativeAudioEngine.nativeSetTrackEq(idx, enabled, low, mid, high)
        updateTrack(idx) { it.copy(fx = it.fx.copy(eqEnabled = enabled, eqLowDb = low, eqMidDb = mid, eqHighDb = high)) }
    }

    fun updateTrackCompressor(idx: Int, enabled: Boolean, thresh: Float, ratio: Float, makeup: Float) {
        NativeAudioEngine.nativeSetTrackCompressor(idx, enabled, thresh, ratio, makeup)
        updateTrack(idx) { it.copy(fx = it.fx.copy(compEnabled = enabled, compThreshDb = thresh, compRatio = ratio, compMakeupDb = makeup)) }
    }

    fun updateTrackGrandTune(idx: Int, gt: GrandTuneSettings) {
        NativeAudioEngine.nativeSetTrackGrandTune(idx, gt.enabled, gt.autoKey, gt.manualKey, gt.manualScale, gt.retuneSpeed, gt.humanize)
        updateTrack(idx) { it.copy(fx = it.fx.copy(grandTune = gt)) }
    }

    // Send FX & Sub-buses
    fun updateReverb(room: Float, damp: Float, wet: Float) {
        NativeAudioEngine.nativeSetReverbParams(room, damp, wet)
        _uiState.update { it.copy(reverbRoom = room, reverbDamp = damp, reverbWet = wet) }
    }

    fun updateDelay(timeMs: Float, fb: Float, wet: Float) {
        NativeAudioEngine.nativeSetDelayParams(timeMs, fb, wet)
        _uiState.update { it.copy(delayTimeMs = timeMs, delayFeedback = fb, delayWet = wet) }
    }

    fun setSubBusGain(busIdx: Int, gain: Float) {
        NativeAudioEngine.nativeSetSubBusGain(busIdx, gain)
        _uiState.update {
            if (busIdx == 1) it.copy(vocalBusGain = gain) else it.copy(beatBusGain = gain)
        }
    }

    // Mastering
    fun updateMasterSettings(m: MasterSettings) {
        NativeAudioEngine.nativeSetMasterEq(m.eqEnabled, m.eqLowDb, m.eqMidDb, m.eqHighDb)
        NativeAudioEngine.nativeSetMasterLimiter(m.limiterEnabled, m.driveDb, m.ceilingDb)
        _uiState.update { it.copy(master = m) }
    }

    fun exportWav() {
        viewModelScope.launch {
            if (NativeAudioEngine.nativeGetMaxFrames() <= 0L) {
                _uiState.update { it.copy(statusMessage = "Hakuna sauti ya ku-export bado.") }
                return@launch
            }
            _uiState.update { it.copy(isPlaying = false, isRecording = false, statusMessage = "Ina-master na kuhifadhi WAV...") }

            val resultMsg = withContext(Dispatchers.IO) {
                val app = getApplication<Application>()
                val stamp = SimpleDateFormat("yyyyMMdd_HHmmss", Locale.US).format(Date())
                val fileName = "GrandAudioStudio_$stamp.wav"
                val tempFile = File(app.cacheDir, fileName)

                if (!NativeAudioEngine.nativeExportWav(tempFile.absolutePath) || !tempFile.exists()) {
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
                        "Master WAV imehifadhiwa: Music/GrandAudioStudio/$fileName"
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

    private fun updateTrack(idx: Int, transform: (TrackUiState) -> TrackUiState) {
        _uiState.update { s ->
            s.copy(tracks = s.tracks.map { if (it.engineIndex == idx) transform(it) else it })
        }
    }

    private fun startTelemetryLoop() {
        viewModelScope.launch(Dispatchers.Default) {
            var tick = 0
            while (isActive) {
                val s = _uiState.value
                val playhead = NativeAudioEngine.nativeGetPlayheadFrame()
                val maxF = NativeAudioEngine.nativeGetMaxFrames()
                val peakL = NativeAudioEngine.nativeGetMasterPeakL()
                val peakR = NativeAudioEngine.nativeGetMasterPeakR()
                val rmsL = NativeAudioEngine.nativeGetMasterRmsL()
                val rmsR = NativeAudioEngine.nativeGetMasterRmsR()
                val grDb = NativeAudioEngine.nativeGetMasterGrDb()
                val corr = NativeAudioEngine.nativeGetStereoCorrelation()

                val sel = s.selectedTrackIdx
                val gtHz = NativeAudioEngine.nativeGetGrandTunePitchHz(sel)
                val gtDetMidi = NativeAudioEngine.nativeGetGrandTuneDetectedMidi(sel)
                val gtTgtMidi = NativeAudioEngine.nativeGetGrandTuneTargetMidi(sel)
                val gtCents = NativeAudioEngine.nativeGetGrandTuneCents(sel)
                val gtKey = NativeAudioEngine.nativeGetGrandTuneActiveKey(sel)
                val gtScale = NativeAudioEngine.nativeGetGrandTuneActiveScale(sel)

                val refreshClips = (tick % 5 == 0)
                val updatedTracks = s.tracks.map { t ->
                    val pk = NativeAudioEngine.nativeGetTrackPeak(t.engineIndex)
                    val newClips = if (refreshClips) {
                        parseClipsMeta(t.engineIndex, NativeAudioEngine.nativeGetTrackClipsMeta(t.engineIndex), t.clips)
                    } else t.clips
                    t.copy(peak = pk, clips = newClips)
                }

                _uiState.update {
                    it.copy(
                        playheadFrame = playhead,
                        maxFrames = maxF,
                        masterPeakL = peakL,
                        masterPeakR = peakR,
                        masterRmsL = rmsL,
                        masterRmsR = rmsR,
                        masterGrDb = grDb,
                        stereoCorr = corr,
                        gtPitchHz = gtHz,
                        gtDetectedNote = midiToNoteName(gtDetMidi),
                        gtTargetNote = midiToNoteName(gtTgtMidi),
                        gtCents = gtCents,
                        gtActiveKey = gtKey,
                        gtActiveScale = gtScale,
                        tracks = updatedTracks
                    )
                }
                tick++
                delay(40L)
            }
        }
    }

    private fun parseClipsMeta(trackIdx: Int, raw: String, prevClips: List<ClipUiState>): List<ClipUiState> {
        if (raw.isBlank()) return emptyList()
        val prevMap = prevClips.associateBy { it.clipIndex }
        return raw.lineSequence().filter { it.isNotBlank() }.mapNotNull { line ->
            val p = line.split('|')
            if (p.size < 6) return@mapNotNull null
            val cIdx = p[0].toIntOrNull() ?: return@mapNotNull null
            val start = p[1].toLongOrNull() ?: 0L
            val trimS = p[2].toLongOrNull() ?: 0L
            val len = p[3].toLongOrNull() ?: 0L
            val total = p[4].toLongOrNull() ?: 0L
            val name = p[5]

            val prev = prevMap[cIdx]
            val needWave = prev == null || prev.lengthFrames != len || prev.trimStartFrame != trimS
            val wf = if (needWave && len > 0L) {
                NativeAudioEngine.nativeGetClipWaveform(trackIdx, cIdx, 48).toList()
            } else {
                prev?.waveform ?: emptyList()
            }
            ClipUiState(cIdx, start, trimS, len, total, name, wf)
        }.toList()
    }

    private fun midiToNoteName(midi: Int): String {
        if (midi < 0 || midi > 127) return "--"
        val names = arrayOf("C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B")
        return "${names[midi % 12]}${(midi / 12) - 1}"
    }

    override fun onCleared() {
        super.onCleared()
        NativeAudioEngine.nativeStop()
    }
}
