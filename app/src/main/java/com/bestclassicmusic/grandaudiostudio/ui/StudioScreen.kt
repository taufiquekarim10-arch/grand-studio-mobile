package com.bestclassicmusic.grandaudiostudio.ui

import androidx.compose.foundation.Canvas
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.layout.*
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.items
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.filled.*
import androidx.compose.material3.*
import androidx.compose.runtime.Composable
import androidx.compose.runtime.collectAsState
import androidx.compose.runtime.getValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.geometry.CornerRadius
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import com.bestclassicmusic.grandaudiostudio.ui.theme.StudioColors
import java.util.Locale
import kotlin.math.roundToInt

@Composable
fun StudioScreen(
    viewModel: StudioViewModel,
    onRequestMicPermission: () -> Unit
) {
    val state by viewModel.uiState.collectAsState()

    Scaffold(
        containerColor = StudioColors.Background,
        topBar = {
            StudioTopBar(
                state = state,
                onPlayPause = { viewModel.togglePlayPause() },
                onStop = { viewModel.stopAndRewind() },
                onRecord = {
                    if (!state.hasMicPermission) onRequestMicPermission()
                    else viewModel.toggleRecord()
                },
                onToggleMonitor = { viewModel.toggleMonitor() },
                onExportWav = { viewModel.exportWav() }
            )
        },
        bottomBar = {
            GrandTuneBottomStrip(
                state = state,
                onToggleGrandTune = { viewModel.toggleGrandTune() },
                onAddTrack = { viewModel.addTrack() }
            )
        }
    ) { padding ->
        Column(
            modifier = Modifier
                .fillMaxSize()
                .padding(padding)
                .padding(horizontal = 12.dp, vertical = 8.dp)
        ) {
            if (!state.hasMicPermission) {
                Surface(
                    color = StudioColors.RecordRed.copy(alpha = 0.16f),
                    shape = RoundedCornerShape(10.dp),
                    modifier = Modifier
                        .fillMaxWidth()
                        .padding(bottom = 8.dp)
                        .clickable { onRequestMicPermission() }
                ) {
                    Row(
                        modifier = Modifier.padding(12.dp),
                        verticalAlignment = Alignment.CenterVertically
                    ) {
                        Icon(Icons.Default.Mic, contentDescription = null, tint = StudioColors.RecordRed)
                        Spacer(Modifier.width(10.dp))
                        Text(
                            "Bofya hapa kuruhusu Microphone ili uweze kurekodi sauti.",
                            color = StudioColors.TextPrimary,
                            fontSize = 13.sp
                        )
                    }
                }
            }

            state.statusMessage?.let { msg ->
                Surface(
                    color = StudioColors.SurfaceCard,
                    shape = RoundedCornerShape(8.dp),
                    modifier = Modifier
                        .fillMaxWidth()
                        .padding(bottom = 8.dp)
                        .border(1.dp, StudioColors.Border, RoundedCornerShape(8.dp))
                ) {
                    Row(
                        modifier = Modifier.padding(horizontal = 12.dp, vertical = 8.dp),
                        verticalAlignment = Alignment.CenterVertically,
                        horizontalArrangement = Arrangement.SpaceBetween
                    ) {
                        Text(
                            text = msg,
                            color = StudioColors.GoldAccent,
                            fontSize = 12.sp,
                            modifier = Modifier.weight(1f)
                        )
                        IconButton(
                            onClick = { viewModel.clearStatusMessage() },
                            modifier = Modifier.size(24.dp)
                        ) {
                            Icon(Icons.Default.Close, contentDescription = "Funga", tint = StudioColors.TextSecondary, modifier = Modifier.size(16.dp))
                        }
                    }
                }
            }

            LazyColumn(
                verticalArrangement = Arrangement.spacedBy(10.dp),
                modifier = Modifier.fillMaxSize()
            ) {
                items(state.tracks, key = { it.engineIndex }) { track ->
                    TrackCard(
                        track = track,
                        canDelete = state.tracks.size > 1,
                        onToggleMute = { viewModel.toggleTrackMute(track.engineIndex) },
                        onToggleSolo = { viewModel.toggleTrackSolo(track.engineIndex) },
                        onToggleArm = { viewModel.toggleTrackArmed(track.engineIndex) },
                        onGainChange = { viewModel.setTrackGain(track.engineIndex, it) },
                        onPanChange = { viewModel.setTrackPan(track.engineIndex, it) },
                        onDelete = { viewModel.removeTrack(track.engineIndex) }
                    )
                }
            }
        }
    }
}

@Composable
private fun StudioTopBar(
    state: StudioUiState,
    onPlayPause: () -> Unit,
    onStop: () -> Unit,
    onRecord: () -> Unit,
    onToggleMonitor: () -> Unit,
    onExportWav: () -> Unit
) {
    Surface(
        color = StudioColors.SurfaceDark,
        shadowElevation = 4.dp
    ) {
        Column(
            modifier = Modifier
                .fillMaxWidth()
                .statusBarsPadding()
                .padding(horizontal = 12.dp, vertical = 10.dp)
        ) {
            Row(
                modifier = Modifier.fillMaxWidth(),
                verticalAlignment = Alignment.CenterVertically,
                horizontalArrangement = Arrangement.SpaceBetween
            ) {
                Column {
                    Text(
                        text = "GRAND AUDIO STUDIO",
                        color = StudioColors.GoldAccent,
                        fontWeight = FontWeight.Bold,
                        fontSize = 15.sp,
                        letterSpacing = 1.sp
                    )
                    Text(
                        text = "Best Classic Music  •  ${state.sampleRate / 1000}kHz",
                        color = StudioColors.TextSecondary,
                        fontSize = 11.sp
                    )
                }

                Column(horizontalAlignment = Alignment.End) {
                    Text(
                        text = formatTimecode(state.playheadSeconds),
                        color = StudioColors.CyanAccent,
                        fontFamily = FontFamily.Monospace,
                        fontWeight = FontWeight.Bold,
                        fontSize = 15.sp
                    )
                    Spacer(Modifier.height(3.dp))
                    MasterMeterBar(level = state.masterPeakL)
                    Spacer(Modifier.height(2.dp))
                    MasterMeterBar(level = state.masterPeakR)
                }
            }

            Spacer(Modifier.height(10.dp))

            Row(
                modifier = Modifier.fillMaxWidth(),
                verticalAlignment = Alignment.CenterVertically,
                horizontalArrangement = Arrangement.SpaceBetween
            ) {
                Row(horizontalArrangement = Arrangement.spacedBy(8.dp), verticalAlignment = Alignment.CenterVertically) {
                    FilledIconButton(
                        onClick = onStop,
                        colors = IconButtonDefaults.filledIconButtonColors(containerColor = StudioColors.SurfaceCard)
                    ) {
                        Icon(Icons.Default.Stop, contentDescription = "Stop", tint = StudioColors.TextPrimary)
                    }

                    FilledIconButton(
                        onClick = onPlayPause,
                        colors = IconButtonDefaults.filledIconButtonColors(
                            containerColor = if (state.isPlaying) StudioColors.PlayGreen else StudioColors.SurfaceCard
                        )
                    ) {
                        Icon(
                            imageVector = if (state.isPlaying) Icons.Default.Pause else Icons.Default.PlayArrow,
                            contentDescription = "Play/Pause",
                            tint = if (state.isPlaying) Color.Black else StudioColors.PlayGreen
                        )
                    }

                    FilledIconButton(
                        onClick = onRecord,
                        colors = IconButtonDefaults.filledIconButtonColors(
                            containerColor = if (state.isRecording) StudioColors.RecordRed else StudioColors.SurfaceCard
                        )
                    ) {
                        Icon(
                            imageVector = Icons.Default.FiberManualRecord,
                            contentDescription = "Record",
                            tint = if (state.isRecording) Color.White else StudioColors.RecordRed
                        )
                    }

                    IconButton(
                        onClick = onToggleMonitor,
                        modifier = Modifier
                            .clip(CircleShape)
                            .background(if (state.monitorEnabled) StudioColors.CyanAccent.copy(alpha = 0.2f) else Color.Transparent)
                    ) {
                        Icon(
                            imageVector = Icons.Default.Headphones,
                            contentDescription = "Monitor",
                            tint = if (state.monitorEnabled) StudioColors.CyanAccent else StudioColors.TextSecondary
                        )
                    }
                }

                Button(
                    onClick = onExportWav,
                    colors = ButtonDefaults.buttonColors(
                        containerColor = StudioColors.GoldAccent,
                        contentColor = Color.Black
                    ),
                    contentPadding = PaddingValues(horizontal = 12.dp, vertical = 6.dp),
                    shape = RoundedCornerShape(8.dp)
                ) {
                    Icon(Icons.Default.Save, contentDescription = null, modifier = Modifier.size(16.dp))
                    Spacer(Modifier.width(6.dp))
                    Text("WAV", fontWeight = FontWeight.Bold, fontSize = 12.sp)
                }
            }
        }
    }
}

@Composable
private fun TrackCard(
    track: TrackUiState,
    canDelete: Boolean,
    onToggleMute: () -> Unit,
    onToggleSolo: () -> Unit,
    onToggleArm: () -> Unit,
    onGainChange: (Float) -> Unit,
    onPanChange: (Float) -> Unit,
    onDelete: () -> Unit
) {
    val trackColor = track.color

    Surface(
        color = StudioColors.SurfaceCard,
        shape = RoundedCornerShape(12.dp),
        modifier = Modifier
            .fillMaxWidth()
            .border(
                width = 1.dp,
                color = if (track.armed) StudioColors.RecordRed.copy(alpha = 0.65f) else StudioColors.Border,
                shape = RoundedCornerShape(12.dp)
            )
    ) {
        Row(modifier = Modifier.fillMaxWidth()) {
            Box(
                modifier = Modifier
                    .width(6.dp)
                    .height(148.dp)
                    .background(trackColor)
            )

            Column(
                modifier = Modifier
                    .weight(1f)
                    .padding(10.dp)
            ) {
                Row(
                    modifier = Modifier.fillMaxWidth(),
                    verticalAlignment = Alignment.CenterVertically,
                    horizontalArrangement = Arrangement.SpaceBetween
                ) {
                    Text(
                        text = track.name,
                        color = StudioColors.TextPrimary,
                        fontWeight = FontWeight.SemiBold,
                        fontSize = 14.sp
                    )

                    Row(horizontalArrangement = Arrangement.spacedBy(6.dp), verticalAlignment = Alignment.CenterVertically) {
                        ChannelTogglePill("R", track.armed, StudioColors.RecordRed, onToggleArm)
                        ChannelTogglePill("M", track.muted, StudioColors.CyanAccent, onToggleMute)
                        ChannelTogglePill("S", track.solo, StudioColors.SoloYellow, onToggleSolo)
                        if (canDelete) {
                            IconButton(onClick = onDelete, modifier = Modifier.size(26.dp)) {
                                Icon(Icons.Default.Delete, contentDescription = "Futa", tint = StudioColors.TextSecondary, modifier = Modifier.size(16.dp))
                            }
                        }
                    }
                }

                Spacer(Modifier.height(6.dp))

                Row(
                    modifier = Modifier.fillMaxWidth(),
                    verticalAlignment = Alignment.CenterVertically
                ) {
                    WaveformCanvas(
                        peaks = track.waveform,
                        color = trackColor,
                        modifier = Modifier
                            .weight(1f)
                            .height(44.dp)
                            .clip(RoundedCornerShape(6.dp))
                            .background(StudioColors.Background)
                    )
                    Spacer(Modifier.width(8.dp))
                    Box(
                        modifier = Modifier
                            .width(8.dp)
                            .height(44.dp)
                            .clip(RoundedCornerShape(4.dp))
                            .background(StudioColors.Background),
                        contentAlignment = Alignment.BottomCenter
                    ) {
                        Box(
                            modifier = Modifier
                                .fillMaxWidth()
                                .fillMaxHeight(track.peak.coerceIn(0f, 1f))
                                .background(if (track.peak > 0.9f) StudioColors.RecordRed else trackColor)
                        )
                    }
                }

                Spacer(Modifier.height(6.dp))

                Row(
                    modifier = Modifier.fillMaxWidth(),
                    verticalAlignment = Alignment.CenterVertically
                ) {
                    Text("VOL", color = StudioColors.TextSecondary, fontSize = 10.sp, modifier = Modifier.width(28.dp))
                    Slider(
                        value = track.gain,
                        onValueChange = onGainChange,
                        valueRange = 0f..1.4f,
                        colors = SliderDefaults.colors(thumbColor = trackColor, activeTrackColor = trackColor),
                        modifier = Modifier
                            .weight(1.3f)
                            .height(28.dp)
                    )
                    Spacer(Modifier.width(8.dp))
                    Text("PAN", color = StudioColors.TextSecondary, fontSize = 10.sp, modifier = Modifier.width(28.dp))
                    Slider(
                        value = track.pan,
                        onValueChange = onPanChange,
                        valueRange = -1f..1f,
                        colors = SliderDefaults.colors(thumbColor = StudioColors.GoldAccent, activeTrackColor = StudioColors.GoldAccent),
                        modifier = Modifier
                            .weight(1f)
                            .height(28.dp)
                    )
                }
            }
        }
    }
}

@Composable
private fun ChannelTogglePill(
    label: String,
    active: Boolean,
    activeColor: Color,
    onClick: () -> Unit
) {
    Box(
        modifier = Modifier
            .size(width = 30.dp, height = 24.dp)
            .clip(RoundedCornerShape(6.dp))
            .background(if (active) activeColor else StudioColors.Background)
            .border(1.dp, if (active) activeColor else StudioColors.Border, RoundedCornerShape(6.dp))
            .clickable(onClick = onClick),
        contentAlignment = Alignment.Center
    ) {
        Text(
            text = label,
            color = if (active) Color.Black else StudioColors.TextSecondary,
            fontWeight = FontWeight.Bold,
            fontSize = 11.sp
        )
    }
}

@Composable
private fun WaveformCanvas(
    peaks: List<Float>,
    color: Color,
    modifier: Modifier = Modifier
) {
    Canvas(modifier = modifier) {
        val midY = size.height / 2f
        drawLine(
            color = StudioColors.Border,
            start = Offset(0f, midY),
            end = Offset(size.width, midY),
            strokeWidth = 1f
        )
        if (peaks.isEmpty()) return@Canvas

        val barWidth = (size.width / peaks.size).coerceAtLeast(2f)
        peaks.forEachIndexed { idx, amp ->
            val h = (amp.coerceIn(0.02f, 1f) * size.height * 0.9f)
            val x = idx * (size.width / peaks.size)
            drawRoundRect(
                color = color.copy(alpha = 0.85f),
                topLeft = Offset(x, midY - h / 2f),
                size = Size((barWidth * 0.7f).coerceAtLeast(1.5f), h),
                cornerRadius = CornerRadius(2f, 2f)
            )
        }
    }
}

@Composable
private fun MasterMeterBar(level: Float) {
    val clamped = level.coerceIn(0f, 1f)
    Box(
        modifier = Modifier
            .width(96.dp)
            .height(5.dp)
            .clip(RoundedCornerShape(3.dp))
            .background(StudioColors.Background)
    ) {
        Box(
            modifier = Modifier
                .fillMaxHeight()
                .fillMaxWidth(clamped)
                .background(
                    when {
                        clamped > 0.92f -> StudioColors.RecordRed
                        clamped > 0.75f -> StudioColors.SoloYellow
                        else -> StudioColors.PlayGreen
                    }
                )
        )
    }
}

@Composable
private fun GrandTuneBottomStrip(
    state: StudioUiState,
    onToggleGrandTune: () -> Unit,
    onAddTrack: () -> Unit
) {
    Surface(
        color = StudioColors.SurfaceDark,
        tonalElevation = 6.dp
    ) {
        Row(
            modifier = Modifier
                .fillMaxWidth()
                .navigationBarsPadding()
                .padding(horizontal = 12.dp, vertical = 10.dp),
            verticalAlignment = Alignment.CenterVertically,
            horizontalArrangement = Arrangement.SpaceBetween
        ) {
            Row(
                verticalAlignment = Alignment.CenterVertically,
                modifier = Modifier
                    .weight(1f)
                    .clip(RoundedCornerShape(10.dp))
                    .background(StudioColors.SurfaceCard)
                    .border(
                        1.dp,
                        if (state.grandTuneEnabled) StudioColors.CyanAccent.copy(alpha = 0.5f) else StudioColors.Border,
                        RoundedCornerShape(10.dp)
                    )
                    .clickable(onClick = onToggleGrandTune)
                    .padding(horizontal = 10.dp, vertical = 8.dp)
            ) {
                Icon(
                    imageVector = Icons.Default.Tune,
                    contentDescription = "GRAND TUNE",
                    tint = if (state.grandTuneEnabled) StudioColors.CyanAccent else StudioColors.TextSecondary,
                    modifier = Modifier.size(18.dp)
                )
                Spacer(Modifier.width(8.dp))
                Column {
                    Text(
                        text = if (state.grandTuneEnabled) "GRAND TUNE: ON" else "GRAND TUNE: BYPASS",
                        color = StudioColors.TextSecondary,
                        fontSize = 10.sp,
                        fontWeight = FontWeight.Bold
                    )
                    val pitchText = if (state.detectedHz > 0f) {
                        val centsInt = state.centsDeviation.roundToInt()
                        val sign = if (centsInt >= 0) "+" else ""
                        String.format(
                            Locale.US,
                            "%s  (%.1f Hz  %s%d ct)",
                            state.detectedNote,
                            state.detectedHz,
                            sign,
                            centsInt
                        )
                    } else {
                        "Inasubiri sauti ya mic..."
                    }
                    Text(
                        text = pitchText,
                        color = if (state.detectedHz > 0f) StudioColors.CyanAccent else StudioColors.TextPrimary,
                        fontFamily = FontFamily.Monospace,
                        fontSize = 12.sp,
                        fontWeight = FontWeight.SemiBold
                    )
                }
            }

            Spacer(Modifier.width(10.dp))

            Button(
                onClick = onAddTrack,
                colors = ButtonDefaults.buttonColors(
                    containerColor = StudioColors.SurfaceCard,
                    contentColor = StudioColors.GoldAccent
                ),
                shape = RoundedCornerShape(10.dp),
                contentPadding = PaddingValues(horizontal = 12.dp, vertical = 10.dp),
                modifier = Modifier.border(1.dp, StudioColors.GoldAccent.copy(alpha = 0.5f), RoundedCornerShape(10.dp))
            ) {
                Icon(Icons.Default.Add, contentDescription = "Add Track", modifier = Modifier.size(18.dp))
                Spacer(Modifier.width(4.dp))
                Text("Track", fontWeight = FontWeight.Bold, fontSize = 12.sp)
            }
        }
    }
}

private fun formatTimecode(seconds: Double): String {
    val totalTenths = (seconds * 10.0).toLong().coerceAtLeast(0L)
    val mins = totalTenths / 600
    val secs = (totalTenths / 10) % 60
    val tenths = totalTenths % 10
    return String.format(Locale.US, "%02d:%02d.%d", mins, secs, tenths)
}
