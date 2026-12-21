package com.bestclassicmusic.grandaudiostudio.ui

import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.layout.*
import androidx.compose.foundation.lazy.LazyRow
import androidx.compose.foundation.lazy.items
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.verticalScroll
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.filled.Tune
import androidx.compose.material3.*
import androidx.compose.runtime.Composable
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
import kotlin.math.roundToInt

private val KEY_NAMES = listOf("C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B")
private val SCALE_NAMES = listOf("Major", "Minor", "Chromatic", "Pentatonic")

@Composable
fun FxAndTuneView(
    state: StudioUiState,
    viewModel: StudioViewModel
) {
    val track = state.tracks.find { it.engineIndex == state.selectedTrackIdx } ?: state.tracks.firstOrNull() ?: return
    val fx = track.fx
    val gt = fx.grandTune

    Column(
        modifier = Modifier
            .fillMaxSize()
            .verticalScroll(rememberScrollState()),
        verticalArrangement = Arrangement.spacedBy(10.dp)
    ) {
        LazyRow(horizontalArrangement = Arrangement.spacedBy(6.dp)) {
            items(state.tracks, key = { it.engineIndex }) { t ->
                val sel = t.engineIndex == track.engineIndex
                Box(
                    modifier = Modifier
                        .clip(RoundedCornerShape(8.dp))
                        .background(if (sel) t.color else StudioColors.SurfaceCard)
                        .border(1.dp, if (sel) t.color else StudioColors.Border, RoundedCornerShape(8.dp))
                        .clickable { viewModel.selectTrack(t.engineIndex) }
                        .padding(horizontal = 12.dp, vertical = 6.dp)
                ) {
                    Text(
                        text = t.name,
                        color = if (sel) Color.Black else StudioColors.TextPrimary,
                        fontWeight = FontWeight.Bold,
                        fontSize = 12.sp
                    )
                }
            }
        }

        Surface(
            color = StudioColors.SurfaceCard,
            shape = RoundedCornerShape(12.dp),
            modifier = Modifier
                .fillMaxWidth()
                .border(1.dp, if (gt.enabled) StudioColors.CyanAccent else StudioColors.Border, RoundedCornerShape(12.dp))
        ) {
            Column(modifier = Modifier.padding(12.dp), verticalArrangement = Arrangement.spacedBy(8.dp)) {
                Row(
                    modifier = Modifier.fillMaxWidth(),
                    horizontalArrangement = Arrangement.SpaceBetween,
                    verticalAlignment = Alignment.CenterVertically
                ) {
                    Row(verticalAlignment = Alignment.CenterVertically) {
                        Icon(Icons.Default.Tune, contentDescription = null, tint = StudioColors.CyanAccent)
                        Spacer(Modifier.width(8.dp))
                        Column {
                            Text("GRAND TUNE", color = StudioColors.CyanAccent, fontWeight = FontWeight.Bold, fontSize = 15.sp)
                            Text("Natural Auto-Tune Engine", color = StudioColors.TextSecondary, fontSize = 10.sp)
                        }
                    }
                    Switch(
                        checked = gt.enabled,
                        onCheckedChange = { viewModel.updateTrackGrandTune(track.engineIndex, gt.copy(enabled = it)) }
                    )
                }

                Surface(
                    color = StudioColors.Background,
                    shape = RoundedCornerShape(8.dp),
                    modifier = Modifier.fillMaxWidth()
                ) {
                    Row(
                        modifier = Modifier.padding(10.dp),
                        horizontalArrangement = Arrangement.SpaceBetween,
                        verticalAlignment = Alignment.CenterVertically
                    ) {
                        Column {
                            Text("Detected -> Target", color = StudioColors.TextSecondary, fontSize = 10.sp)
                            val pitchDisplay = if (state.gtPitchHz > 0f) {
                                "${state.gtDetectedNote} (${String.format(Locale.US, "%.1f", state.gtPitchHz)}Hz)  ->  ${state.gtTargetNote}"
                            } else {
                                "--  ->  --"
                            }
                            Text(pitchDisplay, color = StudioColors.CyanAccent, fontFamily = FontFamily.Monospace, fontWeight = FontWeight.Bold, fontSize = 13.sp)
                        }
                        val activeKeyText = "${KEY_NAMES[state.gtActiveKey.coerceIn(0, 11)]} ${SCALE_NAMES.getOrElse(state.gtActiveScale) { "Major" }}"
                        Text(
                            text = if (gt.autoKey) "Auto: $activeKeyText" else "Manual: $activeKeyText",
                            color = StudioColors.GoldAccent,
                            fontSize = 11.sp,
                            fontWeight = FontWeight.Bold
                        )
                    }
                }

                Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                    ModeChip("Auto Key & Scale", gt.autoKey) {
                        viewModel.updateTrackGrandTune(track.engineIndex, gt.copy(autoKey = true))
                    }
                    ModeChip("Manual Key", !gt.autoKey) {
                        viewModel.updateTrackGrandTune(track.engineIndex, gt.copy(autoKey = false))
                    }
                }

                if (!gt.autoKey) {
                    Text("Key Selection", color = StudioColors.TextSecondary, fontSize = 11.sp)
                    LazyRow(horizontalArrangement = Arrangement.spacedBy(5.dp)) {
                        items(KEY_NAMES.indices.toList()) { k ->
                            val sel = gt.manualKey == k
                            Box(
                                modifier = Modifier
                                    .clip(RoundedCornerShape(6.dp))
                                    .background(if (sel) StudioColors.GoldAccent else StudioColors.Background)
                                    .clickable { viewModel.updateTrackGrandTune(track.engineIndex, gt.copy(manualKey = k)) }
                                    .padding(horizontal = 10.dp, vertical = 5.dp)
                            ) {
                                Text(KEY_NAMES[k], color = if (sel) Color.Black else StudioColors.TextPrimary, fontSize = 11.sp, fontWeight = FontWeight.Bold)
                            }
                        }
                    }

                    Text("Scale Selection", color = StudioColors.TextSecondary, fontSize = 11.sp)
                    Row(horizontalArrangement = Arrangement.spacedBy(6.dp)) {
                        SCALE_NAMES.forEachIndexed { idx, sName ->
                            ModeChip(sName, gt.manualScale == idx) {
                                viewModel.updateTrackGrandTune(track.engineIndex, gt.copy(manualScale = idx))
                            }
                        }
                    }
                }

                LabeledSlider(
                    "Retune Speed", gt.retuneSpeed, 0f..1f,
                    if (gt.retuneSpeed > 0.8f) "Fast (Hard)" else if (gt.retuneSpeed < 0.35f) "Slow (Natural)" else "Balanced",
                    StudioColors.CyanAccent
                ) {
                    viewModel.updateTrackGrandTune(track.engineIndex, gt.copy(retuneSpeed = it))
                }
                LabeledSlider(
                    "Humanize", gt.humanize, 0f..1f, "${(gt.humanize * 100).roundToInt()}%", StudioColors.GoldAccent
                ) {
                    viewModel.updateTrackGrandTune(track.engineIndex, gt.copy(humanize = it))
                }
            }
        }

        FxCard(
            title = "Noise Reduction (HPF + Adaptive Gate)",
            enabled = fx.nrEnabled,
            accent = StudioColors.PlayGreen,
            onToggle = { viewModel.updateTrackNoiseReducer(track.engineIndex, it, fx.nrThreshDb, fx.nrAmount) }
        ) {
            LabeledSlider("Threshold", fx.nrThreshDb, -70f..-15f, "${fx.nrThreshDb.roundToInt()} dB", StudioColors.PlayGreen) {
                viewModel.updateTrackNoiseReducer(track.engineIndex, fx.nrEnabled, it, fx.nrAmount)
            }
            LabeledSlider("Reduction", fx.nrAmount, 0f..1f, "${(fx.nrAmount * 100).roundToInt()}%", StudioColors.PlayGreen) {
                viewModel.updateTrackNoiseReducer(track.engineIndex, fx.nrEnabled, fx.nrThreshDb, it)
            }
        }

        FxCard(
            title = "3-Band Parametric EQ",
            enabled = fx.eqEnabled,
            accent = StudioColors.GoldAccent,
            onToggle = { viewModel.updateTrackEq(track.engineIndex, it, fx.eqLowDb, fx.eqMidDb, fx.eqHighDb) }
        ) {
            LabeledSlider("Low (110Hz)", fx.eqLowDb, -12f..12f, "${String.format(Locale.US, "%+.1f", fx.eqLowDb)} dB", StudioColors.GoldAccent) {
                viewModel.updateTrackEq(track.engineIndex, fx.eqEnabled, it, fx.eqMidDb, fx.eqHighDb)
            }
            LabeledSlider("Mid (1.2kHz)", fx.eqMidDb, -12f..12f, "${String.format(Locale.US, "%+.1f", fx.eqMidDb)} dB", StudioColors.GoldAccent) {
                viewModel.updateTrackEq(track.engineIndex, fx.eqEnabled, fx.eqLowDb, it, fx.eqHighDb)
            }
            LabeledSlider("High (7.5kHz)", fx.eqHighDb, -12f..12f, "${String.format(Locale.US, "%+.1f", fx.eqHighDb)} dB", StudioColors.GoldAccent) {
                viewModel.updateTrackEq(track.engineIndex, fx.eqEnabled, fx.eqLowDb, fx.eqMidDb, it)
            }
        }

        FxCard(
            title = "Dynamics Compressor",
            enabled = fx.compEnabled,
            accent = StudioColors.PurpleAccent,
            onToggle = { viewModel.updateTrackCompressor(track.engineIndex, it, fx.compThreshDb, fx.compRatio, fx.compMakeupDb) }
        ) {
            LabeledSlider("Threshold", fx.compThreshDb, -42f..0f, "${fx.compThreshDb.roundToInt()} dB", StudioColors.PurpleAccent) {
                viewModel.updateTrackCompressor(track.engineIndex, fx.compEnabled, it, fx.compRatio, fx.compMakeupDb)
            }
            LabeledSlider("Ratio", fx.compRatio, 1f..16f, "${String.format(Locale.US, "%.1f", fx.compRatio)}:1", StudioColors.PurpleAccent) {
                viewModel.updateTrackCompressor(track.engineIndex, fx.compEnabled, fx.compThreshDb, it, fx.compMakeupDb)
            }
            LabeledSlider("Makeup Gain", fx.compMakeupDb, 0f..18f, "+${fx.compMakeupDb.roundToInt()} dB", StudioColors.PurpleAccent) {
                viewModel.updateTrackCompressor(track.engineIndex, fx.compEnabled, fx.compThreshDb, fx.compRatio, it)
            }
        }
    }
}

@Composable
private fun ModeChip(label: String, selected: Boolean, onClick: () -> Unit) {
    Box(
        modifier = Modifier
            .clip(RoundedCornerShape(6.dp))
            .background(if (selected) StudioColors.CyanAccent else StudioColors.Background)
            .border(1.dp, if (selected) StudioColors.CyanAccent else StudioColors.Border, RoundedCornerShape(6.dp))
            .clickable(onClick = onClick)
            .padding(horizontal = 10.dp, vertical = 5.dp)
    ) {
        Text(label, color = if (selected) Color.Black else StudioColors.TextPrimary, fontSize = 11.sp, fontWeight = FontWeight.Bold)
    }
}

@Composable
fun FxCard(
    title: String,
    enabled: Boolean,
    accent: Color,
    onToggle: (Boolean) -> Unit,
    content: @Composable ColumnScope.() -> Unit
) {
    Surface(
        color = StudioColors.SurfaceCard,
        shape = RoundedCornerShape(12.dp),
        modifier = Modifier
            .fillMaxWidth()
            .border(1.dp, if (enabled) accent.copy(alpha = 0.7f) else StudioColors.Border, RoundedCornerShape(12.dp))
    ) {
        Column(modifier = Modifier.padding(12.dp), verticalArrangement = Arrangement.spacedBy(4.dp)) {
            Row(
                modifier = Modifier.fillMaxWidth(),
                horizontalArrangement = Arrangement.SpaceBetween,
                verticalAlignment = Alignment.CenterVertically
            ) {
                Text(title, color = if (enabled) accent else StudioColors.TextPrimary, fontWeight = FontWeight.Bold, fontSize = 13.sp)
                Switch(checked = enabled, onCheckedChange = onToggle)
            }
            content()
        }
    }
}
