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
import androidx.compose.material3.*
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import com.bestclassicmusic.grandaudiostudio.ui.theme.StudioColors
import kotlin.math.roundToInt

@Composable
fun MixerView(
    state: StudioUiState,
    viewModel: StudioViewModel
) {
    Column(
        modifier = Modifier
            .fillMaxSize()
            .verticalScroll(rememberScrollState()),
        verticalArrangement = Arrangement.spacedBy(10.dp)
    ) {
        LazyRow(
            horizontalArrangement = Arrangement.spacedBy(8.dp),
            modifier = Modifier.fillMaxWidth()
        ) {
            items(state.tracks, key = { it.engineIndex }) { track ->
                ChannelStripCard(
                    track = track,
                    onGainChange = { viewModel.setTrackGain(track.engineIndex, it) },
                    onPanChange = { viewModel.setTrackPan(track.engineIndex, it) },
                    onSendReverb = { viewModel.setTrackSends(track.engineIndex, it, track.sendDelay) },
                    onSendDelay = { viewModel.setTrackSends(track.engineIndex, track.sendReverb, it) },
                    onCycleRoute = { viewModel.cycleTrackRoute(track.engineIndex) },
                    onToggleArm = { viewModel.toggleTrackArmed(track.engineIndex) },
                    onToggleMute = { viewModel.toggleTrackMute(track.engineIndex) },
                    onToggleSolo = { viewModel.toggleTrackSolo(track.engineIndex) }
                )
            }
        }

        Surface(
            color = StudioColors.SurfaceCard,
            shape = RoundedCornerShape(12.dp),
            modifier = Modifier
                .fillMaxWidth()
                .border(1.dp, StudioColors.Border, RoundedCornerShape(12.dp))
        ) {
            Column(modifier = Modifier.padding(12.dp), verticalArrangement = Arrangement.spacedBy(6.dp)) {
                Text("BUS ROUTING & SEND EFFECTS", color = StudioColors.GoldAccent, fontWeight = FontWeight.Bold, fontSize = 12.sp)

                LabeledSlider("Vocal Bus Vol", state.vocalBusGain, 0f..1.4f, "${(state.vocalBusGain * 100).roundToInt()}%", StudioColors.CyanAccent) {
                    viewModel.setSubBusGain(1, it)
                }
                LabeledSlider("Beat Bus Vol", state.beatBusGain, 0f..1.4f, "${(state.beatBusGain * 100).roundToInt()}%", StudioColors.GoldAccent) {
                    viewModel.setSubBusGain(2, it)
                }

                HorizontalDivider(color = StudioColors.Border, modifier = Modifier.padding(vertical = 4.dp))

                Text("Send A: Stereo Reverb", color = StudioColors.PurpleAccent, fontWeight = FontWeight.SemiBold, fontSize = 12.sp)
                LabeledSlider("Room Size", state.reverbRoom, 0.1f..0.95f, "${(state.reverbRoom * 100).roundToInt()}%", StudioColors.PurpleAccent) {
                    viewModel.updateReverb(it, state.reverbDamp, state.reverbWet)
                }
                LabeledSlider("Damping", state.reverbDamp, 0.05f..0.9f, "${(state.reverbDamp * 100).roundToInt()}%", StudioColors.PurpleAccent) {
                    viewModel.updateReverb(state.reverbRoom, it, state.reverbWet)
                }
                LabeledSlider("Return Wet", state.reverbWet, 0f..1.4f, "${(state.reverbWet * 100).roundToInt()}%", StudioColors.PurpleAccent) {
                    viewModel.updateReverb(state.reverbRoom, state.reverbDamp, it)
                }

                HorizontalDivider(color = StudioColors.Border, modifier = Modifier.padding(vertical = 4.dp))

                Text("Send B: Ping-Pong Delay", color = StudioColors.CyanAccent, fontWeight = FontWeight.SemiBold, fontSize = 12.sp)
                LabeledSlider("Time", state.delayTimeMs, 50f..1000f, "${state.delayTimeMs.roundToInt()}ms", StudioColors.CyanAccent) {
                    viewModel.updateDelay(it, state.delayFeedback, state.delayWet)
                }
                LabeledSlider("Feedback", state.delayFeedback, 0f..0.85f, "${(state.delayFeedback * 100).roundToInt()}%", StudioColors.CyanAccent) {
                    viewModel.updateDelay(state.delayTimeMs, it, state.delayWet)
                }
                LabeledSlider("Return Wet", state.delayWet, 0f..1.4f, "${(state.delayWet * 100).roundToInt()}%", StudioColors.CyanAccent) {
                    viewModel.updateDelay(state.delayTimeMs, state.delayFeedback, it)
                }
            }
        }
    }
}

@Composable
private fun ChannelStripCard(
    track: TrackUiState,
    onGainChange: (Float) -> Unit,
    onPanChange: (Float) -> Unit,
    onSendReverb: (Float) -> Unit,
    onSendDelay: (Float) -> Unit,
    onCycleRoute: () -> Unit,
    onToggleArm: () -> Unit,
    onToggleMute: () -> Unit,
    onToggleSolo: () -> Unit
) {
    val routeName = when (track.routeBus) {
        1 -> "Vocal Bus"
        2 -> "Beat Bus"
        else -> "Master"
    }

    Surface(
        color = StudioColors.SurfaceCard,
        shape = RoundedCornerShape(12.dp),
        modifier = Modifier
            .width(158.dp)
            .border(1.dp, StudioColors.Border, RoundedCornerShape(12.dp))
    ) {
        Column(modifier = Modifier.padding(10.dp), verticalArrangement = Arrangement.spacedBy(5.dp)) {
            Row(verticalAlignment = Alignment.CenterVertically) {
                Box(modifier = Modifier.size(8.dp).clip(RoundedCornerShape(4.dp)).background(track.color))
                Spacer(Modifier.width(6.dp))
                Text(track.name, color = StudioColors.TextPrimary, fontWeight = FontWeight.Bold, fontSize = 12.sp, maxLines = 1, overflow = TextOverflow.Ellipsis)
            }

            Box(
                modifier = Modifier
                    .fillMaxWidth()
                    .clip(RoundedCornerShape(6.dp))
                    .background(StudioColors.Background)
                    .border(1.dp, StudioColors.Border, RoundedCornerShape(6.dp))
                    .clickable(onClick = onCycleRoute)
                    .padding(vertical = 4.dp),
                contentAlignment = Alignment.Center
            ) {
                Text("Out: $routeName", color = StudioColors.GoldAccent, fontSize = 10.sp, fontWeight = FontWeight.Bold)
            }

            Row(horizontalArrangement = Arrangement.SpaceEvenly, modifier = Modifier.fillMaxWidth()) {
                TogglePill("R", track.armed, StudioColors.RecordRed, onToggleArm)
                TogglePill("M", track.muted, StudioColors.CyanAccent, onToggleMute)
                TogglePill("S", track.solo, StudioColors.SoloYellow, onToggleSolo)
            }

            Row(verticalAlignment = Alignment.CenterVertically) {
                Text("VOL ${(track.gain * 100).roundToInt()}%", color = StudioColors.TextSecondary, fontSize = 10.sp, modifier = Modifier.weight(1f))
                Box(
                    modifier = Modifier.width(44.dp).height(6.dp).clip(RoundedCornerShape(3.dp)).background(StudioColors.Background)
                ) {
                    Box(
                        modifier = Modifier.fillMaxHeight().fillMaxWidth(track.peak.coerceIn(0f, 1f))
                            .background(if (track.peak > 0.9f) StudioColors.RecordRed else track.color)
                    )
                }
            }
            Slider(
                value = track.gain, onValueChange = onGainChange, valueRange = 0f..1.4f,
                colors = SliderDefaults.colors(thumbColor = track.color, activeTrackColor = track.color),
                modifier = Modifier.height(24.dp)
            )

            Text("PAN ${if (track.pan == 0f) "C" else "${(track.pan * 100).roundToInt()}"}", color = StudioColors.TextSecondary, fontSize = 10.sp)
            Slider(
                value = track.pan, onValueChange = onPanChange, valueRange = -1f..1f,
                colors = SliderDefaults.colors(thumbColor = StudioColors.GoldAccent, activeTrackColor = StudioColors.GoldAccent),
                modifier = Modifier.height(24.dp)
            )

            Text("Send Rev ${(track.sendReverb * 100).roundToInt()}%", color = StudioColors.PurpleAccent, fontSize = 10.sp)
            Slider(
                value = track.sendReverb, onValueChange = onSendReverb, valueRange = 0f..1f,
                colors = SliderDefaults.colors(thumbColor = StudioColors.PurpleAccent, activeTrackColor = StudioColors.PurpleAccent),
                modifier = Modifier.height(24.dp)
            )

            Text("Send Del ${(track.sendDelay * 100).roundToInt()}%", color = StudioColors.CyanAccent, fontSize = 10.sp)
            Slider(
                value = track.sendDelay, onValueChange = onSendDelay, valueRange = 0f..1f,
                colors = SliderDefaults.colors(thumbColor = StudioColors.CyanAccent, activeTrackColor = StudioColors.CyanAccent),
                modifier = Modifier.height(24.dp)
            )
        }
    }
}

@Composable
fun LabeledSlider(
    label: String,
    value: Float,
    range: ClosedFloatingPointRange<Float>,
    valueLabel: String,
    accent: Color,
    onValueChange: (Float) -> Unit
) {
    Column {
        Row(modifier = Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.SpaceBetween) {
            Text(label, color = StudioColors.TextSecondary, fontSize = 11.sp)
            Text(valueLabel, color = StudioColors.TextPrimary, fontSize = 11.sp, fontWeight = FontWeight.SemiBold)
        }
        Slider(
            value = value.coerceIn(range.start, range.endInclusive),
            onValueChange = onValueChange,
            valueRange = range,
            colors = SliderDefaults.colors(thumbColor = accent, activeTrackColor = accent),
            modifier = Modifier.height(26.dp)
        )
    }
}
