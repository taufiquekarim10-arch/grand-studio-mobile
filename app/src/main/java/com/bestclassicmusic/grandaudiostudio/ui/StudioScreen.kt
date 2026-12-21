package com.bestclassicmusic.grandaudiostudio.ui

import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.layout.*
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
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import com.bestclassicmusic.grandaudiostudio.ui.theme.StudioColors
import java.util.Locale

@Composable
fun StudioScreen(
    viewModel: StudioViewModel,
    onRequestMicPermission: () -> Unit,
    onPickAudioFile: () -> Unit
) {
    val state by viewModel.uiState.collectAsState()
    val sr = state.sampleRate.coerceAtLeast(1).toDouble()

    Scaffold(
        containerColor = StudioColors.Background,
        topBar = {
            Surface(color = StudioColors.SurfaceDark, shadowElevation = 4.dp) {
                Column(
                    modifier = Modifier
                        .fillMaxWidth()
                        .statusBarsPadding()
                        .padding(horizontal = 12.dp, vertical = 8.dp)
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
                                fontSize = 10.sp
                            )
                        }

                        Column(horizontalAlignment = Alignment.End) {
                            Text(
                                text = formatTopTime(state.playheadFrame / sr),
                                color = StudioColors.CyanAccent,
                                fontFamily = FontFamily.Monospace,
                                fontWeight = FontWeight.Bold,
                                fontSize = 14.sp
                            )
                            Spacer(Modifier.height(2.dp))
                            MiniMeter(state.masterPeakL)
                            Spacer(Modifier.height(2.dp))
                            MiniMeter(state.masterPeakR)
                        }
                    }

                    Spacer(Modifier.height(8.dp))

                    Row(
                        modifier = Modifier.fillMaxWidth(),
                        verticalAlignment = Alignment.CenterVertically,
                        horizontalArrangement = Arrangement.SpaceBetween
                    ) {
                        Row(horizontalArrangement = Arrangement.spacedBy(8.dp), verticalAlignment = Alignment.CenterVertically) {
                            FilledIconButton(
                                onClick = { viewModel.stopAndRewind() },
                                colors = IconButtonDefaults.filledIconButtonColors(containerColor = StudioColors.SurfaceCard),
                                modifier = Modifier.size(38.dp)
                            ) {
                                Icon(Icons.Default.Stop, contentDescription = "Stop", tint = StudioColors.TextPrimary)
                            }
                            FilledIconButton(
                                onClick = { viewModel.togglePlayPause() },
                                colors = IconButtonDefaults.filledIconButtonColors(
                                    containerColor = if (state.isPlaying) StudioColors.PlayGreen else StudioColors.SurfaceCard
                                ),
                                modifier = Modifier.size(38.dp)
                            ) {
                                Icon(
                                    if (state.isPlaying) Icons.Default.Pause else Icons.Default.PlayArrow,
                                    contentDescription = "Play/Pause",
                                    tint = if (state.isPlaying) Color.Black else StudioColors.PlayGreen
                                )
                            }
                            FilledIconButton(
                                onClick = {
                                    if (!state.hasMicPermission) onRequestMicPermission()
                                    else viewModel.toggleRecord()
                                },
                                colors = IconButtonDefaults.filledIconButtonColors(
                                    containerColor = if (state.isRecording) StudioColors.RecordRed else StudioColors.SurfaceCard
                                ),
                                modifier = Modifier.size(38.dp)
                            ) {
                                Icon(
                                    Icons.Default.FiberManualRecord,
                                    contentDescription = "Record",
                                    tint = if (state.isRecording) Color.White else StudioColors.RecordRed
                                )
                            }
                            IconButton(
                                onClick = { viewModel.toggleMonitor() },
                                modifier = Modifier
                                    .size(38.dp)
                                    .clip(CircleShape)
                                    .background(if (state.monitorEnabled) StudioColors.CyanAccent.copy(alpha = 0.2f) else Color.Transparent)
                            ) {
                                Icon(
                                    Icons.Default.Headphones,
                                    contentDescription = "Monitor",
                                    tint = if (state.monitorEnabled) StudioColors.CyanAccent else StudioColors.TextSecondary
                                )
                            }
                        }

                        Button(
                            onClick = { viewModel.exportWav() },
                            colors = ButtonDefaults.buttonColors(containerColor = StudioColors.GoldAccent, contentColor = Color.Black),
                            contentPadding = PaddingValues(horizontal = 10.dp, vertical = 4.dp),
                            shape = RoundedCornerShape(8.dp),
                            modifier = Modifier.height(34.dp)
                        ) {
                            Icon(Icons.Default.Save, contentDescription = null, modifier = Modifier.size(15.dp))
                            Spacer(Modifier.width(4.dp))
                            Text("WAV", fontWeight = FontWeight.Bold, fontSize = 11.sp)
                        }
                    }
                }
            }
        },
        bottomBar = {
            Surface(color = StudioColors.SurfaceDark, tonalElevation = 8.dp) {
                Row(
                    modifier = Modifier
                        .fillMaxWidth()
                        .navigationBarsPadding()
                        .padding(horizontal = 8.dp, vertical = 6.dp),
                    horizontalArrangement = Arrangement.SpaceEvenly
                ) {
                    NavTabItem("Timeline", Icons.Default.GraphicEq, state.activeTab == StudioTab.TIMELINE) {
                        viewModel.setTab(StudioTab.TIMELINE)
                    }
                    NavTabItem("Mixer", Icons.Default.Equalizer, state.activeTab == StudioTab.MIXER) {
                        viewModel.setTab(StudioTab.MIXER)
                    }
                    NavTabItem("FX & Tune", Icons.Default.Tune, state.activeTab == StudioTab.FX_TUNE) {
                        viewModel.setTab(StudioTab.FX_TUNE)
                    }
                    NavTabItem("Master", Icons.Default.LibraryMusic, state.activeTab == StudioTab.MASTER) {
                        viewModel.setTab(StudioTab.MASTER)
                    }
                }
            }
        }
    ) { padding ->
        Column(
            modifier = Modifier
                .fillMaxSize()
                .padding(padding)
                .padding(horizontal = 10.dp, vertical = 6.dp)
        ) {
            if (!state.hasMicPermission) {
                Surface(
                    color = StudioColors.RecordRed.copy(alpha = 0.16f),
                    shape = RoundedCornerShape(8.dp),
                    modifier = Modifier
                        .fillMaxWidth()
                        .padding(bottom = 6.dp)
                        .clickable { onRequestMicPermission() }
                ) {
                    Row(modifier = Modifier.padding(10.dp), verticalAlignment = Alignment.CenterVertically) {
                        Icon(Icons.Default.Mic, contentDescription = null, tint = StudioColors.RecordRed, modifier = Modifier.size(18.dp))
                        Spacer(Modifier.width(8.dp))
                        Text("Ruhusu Microphone ili uweze kurekodi sauti.", color = StudioColors.TextPrimary, fontSize = 12.sp)
                    }
                }
            }

            state.statusMessage?.let { msg ->
                Surface(
                    color = StudioColors.SurfaceCard,
                    shape = RoundedCornerShape(8.dp),
                    modifier = Modifier
                        .fillMaxWidth()
                        .padding(bottom = 6.dp)
                        .border(1.dp, StudioColors.Border, RoundedCornerShape(8.dp))
                ) {
                    Row(
                        modifier = Modifier.padding(horizontal = 10.dp, vertical = 6.dp),
                        verticalAlignment = Alignment.CenterVertically,
                        horizontalArrangement = Arrangement.SpaceBetween
                    ) {
                        Text(msg, color = StudioColors.GoldAccent, fontSize = 11.sp, modifier = Modifier.weight(1f))
                        IconButton(onClick = { viewModel.clearStatusMessage() }, modifier = Modifier.size(22.dp)) {
                            Icon(Icons.Default.Close, contentDescription = "Funga", tint = StudioColors.TextSecondary, modifier = Modifier.size(14.dp))
                        }
                    }
                }
            }

            Box(modifier = Modifier.weight(1f)) {
                when (state.activeTab) {
                    StudioTab.TIMELINE -> TimelineView(state, viewModel, onPickAudioFile)
                    StudioTab.MIXER -> MixerView(state, viewModel)
                    StudioTab.FX_TUNE -> FxAndTuneView(state, viewModel)
                    StudioTab.MASTER -> MasterView(state, viewModel)
                }
            }
        }
    }
}

@Composable
private fun NavTabItem(
    label: String,
    icon: androidx.compose.ui.graphics.vector.ImageVector,
    selected: Boolean,
    onClick: () -> Unit
) {
    Column(
        horizontalAlignment = Alignment.CenterHorizontally,
        modifier = Modifier
            .clip(RoundedCornerShape(8.dp))
            .background(if (selected) StudioColors.SurfaceCard else Color.Transparent)
            .clickable(onClick = onClick)
            .padding(horizontal = 12.dp, vertical = 6.dp)
    ) {
        Icon(
            imageVector = icon,
            contentDescription = label,
            tint = if (selected) StudioColors.GoldAccent else StudioColors.TextSecondary,
            modifier = Modifier.size(20.dp)
        )
        Text(
            text = label,
            color = if (selected) StudioColors.GoldAccent else StudioColors.TextSecondary,
            fontSize = 10.sp,
            fontWeight = if (selected) FontWeight.Bold else FontWeight.Normal
        )
    }
}

@Composable
private fun MiniMeter(level: Float) {
    val c = level.coerceIn(0f, 1f)
    Box(
        modifier = Modifier.width(88.dp).height(4.dp).clip(RoundedCornerShape(2.dp)).background(StudioColors.Background)
    ) {
        Box(
            modifier = Modifier.fillMaxHeight().fillMaxWidth(c).background(
                when {
                    c > 0.92f -> StudioColors.RecordRed
                    c > 0.75f -> StudioColors.SoloYellow
                    else -> StudioColors.PlayGreen
                }
            )
        )
    }
}

private fun formatTopTime(seconds: Double): String {
    val t = (seconds * 10.0).toLong().coerceAtLeast(0L)
    return String.format(Locale.US, "%02d:%02d.%d", t / 600, (t / 10) % 60, t % 10)
}
