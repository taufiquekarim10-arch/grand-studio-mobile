package com.bestclassicmusic.grandaudiostudio.ui

import androidx.compose.foundation.Canvas
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.horizontalScroll
import androidx.compose.foundation.layout.*
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.items
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.filled.*
import androidx.compose.material3.*
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.geometry.CornerRadius
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import com.bestclassicmusic.grandaudiostudio.ui.theme.StudioColors
import java.util.Locale
import kotlin.math.max

@Composable
fun TimelineView(
    state: StudioUiState,
    viewModel: StudioViewModel,
    onImportAudioClick: () -> Unit
) {
    val sr = state.sampleRate.coerceAtLeast(1).toDouble()
    val playheadSec = state.playheadFrame / sr
    val maxSec = max(30.0, (state.maxFrames / sr) + 6.0)
    val pxPerSec = 26f
    val timelineWidthDp = (maxSec * pxPerSec).dp

    val selectedTrack = state.tracks.find { it.engineIndex == state.selectedTrackIdx }
    val selectedClip = state.selectedClipIdx?.let { cid -> selectedTrack?.clips?.find { it.clipIndex == cid } }

    Column(modifier = Modifier.fillMaxSize()) {
        Surface(
            color = StudioColors.SurfaceCard,
            shape = RoundedCornerShape(10.dp),
            modifier = Modifier
                .fillMaxWidth()
                .border(1.dp, StudioColors.Border, RoundedCornerShape(10.dp))
        ) {
            Column(modifier = Modifier.padding(horizontal = 10.dp, vertical = 6.dp)) {
                Row(
                    modifier = Modifier.fillMaxWidth(),
                    verticalAlignment = Alignment.CenterVertically,
                    horizontalArrangement = Arrangement.SpaceBetween
                ) {
                    Text(
                        text = "Playhead: ${formatTime(playheadSec)} / ${formatTime(state.maxFrames / sr)}",
                        color = StudioColors.CyanAccent,
                        fontFamily = FontFamily.Monospace,
                        fontSize = 11.sp
                    )
                    Row(horizontalArrangement = Arrangement.spacedBy(6.dp)) {
                        SmallActionBtn("Import", Icons.Default.FolderOpen, StudioColors.CyanAccent) {
                            onImportAudioClick()
                        }
                        SmallActionBtn("Track", Icons.Default.Add, StudioColors.GoldAccent) {
                            viewModel.addTrack()
                        }
                    }
                }
                Slider(
                    value = playheadSec.toFloat().coerceIn(0f, maxSec.toFloat()),
                    onValueChange = { viewModel.seekToSeconds(it.toDouble()) },
                    valueRange = 0f..maxSec.toFloat(),
                    colors = SliderDefaults.colors(
                        thumbColor = StudioColors.CyanAccent,
                        activeTrackColor = StudioColors.CyanAccent
                    ),
                    modifier = Modifier.height(26.dp)
                )
            }
        }

        if (selectedClip != null) {
            Spacer(Modifier.height(6.dp))
            Surface(
                color = StudioColors.SurfaceElevated,
                shape = RoundedCornerShape(10.dp),
                modifier = Modifier
                    .fillMaxWidth()
                    .border(1.dp, StudioColors.GoldAccent.copy(alpha = 0.6f), RoundedCornerShape(10.dp))
            ) {
                Column(modifier = Modifier.padding(8.dp)) {
                    Row(
                        modifier = Modifier.fillMaxWidth(),
                        horizontalArrangement = Arrangement.SpaceBetween,
                        verticalAlignment = Alignment.CenterVertically
                    ) {
                        Text(
                            text = "Clip: ${selectedClip.name} (${String.format(Locale.US, "%.1fs", selectedClip.lengthFrames / sr)})",
                            color = StudioColors.GoldAccent,
                            fontSize = 12.sp,
                            fontWeight = FontWeight.Bold,
                            maxLines = 1,
                            overflow = TextOverflow.Ellipsis,
                            modifier = Modifier.weight(1f)
                        )
                        Row(horizontalArrangement = Arrangement.spacedBy(6.dp)) {
                            SmallActionBtn("Split", Icons.Default.ContentCut, StudioColors.CyanAccent) {
                                viewModel.splitSelectedClipAtPlayhead()
                            }
                            SmallActionBtn("X", Icons.Default.Delete, StudioColors.RecordRed) {
                                viewModel.deleteSelectedClip()
                            }
                        }
                    }
                    Spacer(Modifier.height(6.dp))
                    Row(
                        modifier = Modifier.fillMaxWidth(),
                        horizontalArrangement = Arrangement.SpaceBetween
                    ) {
                        EditNudgeChip("Move <", onClick = { viewModel.moveSelectedClip(-0.5) })
                        EditNudgeChip("Move >", onClick = { viewModel.moveSelectedClip(0.5) })
                        EditNudgeChip("Trim L+", onClick = { viewModel.trimSelectedClipStart(0.25) })
                        EditNudgeChip("Trim L-", onClick = { viewModel.trimSelectedClipStart(-0.25) })
                        EditNudgeChip("Trim R-", onClick = { viewModel.trimSelectedClipEnd(-0.25) })
                        EditNudgeChip("Trim R+", onClick = { viewModel.trimSelectedClipEnd(0.25) })
                    }
                }
            }
        }

        Spacer(Modifier.height(8.dp))

        val hScroll = rememberScrollState()
        LazyColumn(
            verticalArrangement = Arrangement.spacedBy(8.dp),
            modifier = Modifier.fillMaxSize()
        ) {
            items(state.tracks, key = { it.engineIndex }) { track ->
                val isSelectedTrack = track.engineIndex == state.selectedTrackIdx
                Surface(
                    color = StudioColors.SurfaceCard,
                    shape = RoundedCornerShape(10.dp),
                    modifier = Modifier
                        .fillMaxWidth()
                        .border(
                            width = if (isSelectedTrack) 1.5.dp else 1.dp,
                            color = if (isSelectedTrack) track.color else StudioColors.Border,
                            shape = RoundedCornerShape(10.dp)
                        )
                        .clickable { viewModel.selectTrack(track.engineIndex) }
                ) {
                    Column(modifier = Modifier.padding(8.dp)) {
                        Row(
                            modifier = Modifier.fillMaxWidth(),
                            verticalAlignment = Alignment.CenterVertically,
                            horizontalArrangement = Arrangement.SpaceBetween
                        ) {
                            Row(verticalAlignment = Alignment.CenterVertically, modifier = Modifier.weight(1f)) {
                                Box(
                                    modifier = Modifier
                                        .size(width = 5.dp, height = 22.dp)
                                        .clip(RoundedCornerShape(3.dp))
                                        .background(track.color)
                                )
                                Spacer(Modifier.width(8.dp))
                                Text(
                                    text = track.name,
                                    color = StudioColors.TextPrimary,
                                    fontWeight = FontWeight.SemiBold,
                                    fontSize = 13.sp,
                                    maxLines = 1,
                                    overflow = TextOverflow.Ellipsis
                                )
                            }
                            Row(horizontalArrangement = Arrangement.spacedBy(5.dp), verticalAlignment = Alignment.CenterVertically) {
                                TogglePill("R", track.armed, StudioColors.RecordRed) { viewModel.toggleTrackArmed(track.engineIndex) }
                                TogglePill("M", track.muted, StudioColors.CyanAccent) { viewModel.toggleTrackMute(track.engineIndex) }
                                TogglePill("S", track.solo, StudioColors.SoloYellow) { viewModel.toggleTrackSolo(track.engineIndex) }
                                if (state.tracks.size > 1) {
                                    IconButton(onClick = { viewModel.removeTrack(track.engineIndex) }, modifier = Modifier.size(24.dp)) {
                                        Icon(Icons.Default.Delete, contentDescription = "Futa", tint = StudioColors.TextSecondary, modifier = Modifier.size(15.dp))
                                    }
                                }
                            }
                        }

                        Spacer(Modifier.height(6.dp))

                        Box(
                            modifier = Modifier
                                .fillMaxWidth()
                                .height(54.dp)
                                .clip(RoundedCornerShape(6.dp))
                                .background(StudioColors.Background)
                                .horizontalScroll(hScroll)
                        ) {
                            Box(modifier = Modifier.width(timelineWidthDp).fillMaxHeight()) {
                                track.clips.forEach { clip ->
                                    val xDp = ((clip.startFrame / sr) * pxPerSec).dp
                                    val wDp = max(44.0, (clip.lengthFrames / sr) * pxPerSec).dp
                                    val clipSelected = isSelectedTrack && state.selectedClipIdx == clip.clipIndex

                                    Box(
                                        modifier = Modifier
                                            .offset(x = xDp)
                                            .width(wDp)
                                            .fillMaxHeight()
                                            .padding(vertical = 3.dp)
                                            .clip(RoundedCornerShape(6.dp))
                                            .background(track.color.copy(alpha = if (clipSelected) 0.35f else 0.18f))
                                            .border(
                                                width = if (clipSelected) 1.5.dp else 1.dp,
                                                color = if (clipSelected) Color.White else track.color,
                                                shape = RoundedCornerShape(6.dp)
                                            )
                                            .clickable { viewModel.selectClip(track.engineIndex, clip.clipIndex) }
                                    ) {
                                        ClipWaveform(clip.waveform, track.color, Modifier.fillMaxSize())
                                        Text(
                                            text = clip.name,
                                            color = StudioColors.TextPrimary,
                                            fontSize = 9.sp,
                                            fontWeight = FontWeight.Bold,
                                            maxLines = 1,
                                            overflow = TextOverflow.Ellipsis,
                                            modifier = Modifier.padding(horizontal = 4.dp, vertical = 2.dp)
                                        )
                                    }
                                }

                                val phX = (playheadSec * pxPerSec).dp
                                Box(
                                    modifier = Modifier
                                        .offset(x = phX)
                                        .width(2.dp)
                                        .fillMaxHeight()
                                        .background(StudioColors.CyanAccent)
                                )
                            }
                        }
                    }
                }
            }
        }
    }
}

@Composable
private fun ClipWaveform(peaks: List<Float>, color: Color, modifier: Modifier) {
    Canvas(modifier = modifier) {
        if (peaks.isEmpty()) return@Canvas
        val midY = size.height / 2f
        val step = size.width / peaks.size
        peaks.forEachIndexed { idx, amp ->
            val h = amp.coerceIn(0.05f, 1f) * size.height * 0.8f
            drawRoundRect(
                color = color.copy(alpha = 0.8f),
                topLeft = Offset(idx * step, midY - h / 2f),
                size = Size((step * 0.72f).coerceAtLeast(1.5f), h),
                cornerRadius = CornerRadius(2f, 2f)
            )
        }
    }
}

@Composable
private fun SmallActionBtn(label: String, icon: androidx.compose.ui.graphics.vector.ImageVector, color: Color, onClick: () -> Unit) {
    Surface(
        color = color.copy(alpha = 0.16f),
        shape = RoundedCornerShape(6.dp),
        modifier = Modifier
            .border(1.dp, color.copy(alpha = 0.6f), RoundedCornerShape(6.dp))
            .clickable(onClick = onClick)
    ) {
        Row(
            modifier = Modifier.padding(horizontal = 8.dp, vertical = 4.dp),
            verticalAlignment = Alignment.CenterVertically
        ) {
            Icon(icon, contentDescription = label, tint = color, modifier = Modifier.size(14.dp))
            Spacer(Modifier.width(4.dp))
            Text(label, color = color, fontSize = 11.sp, fontWeight = FontWeight.Bold)
        }
    }
}

@Composable
private fun EditNudgeChip(label: String, onClick: () -> Unit) {
    Box(
        modifier = Modifier
            .clip(RoundedCornerShape(6.dp))
            .background(StudioColors.Background)
            .border(1.dp, StudioColors.Border, RoundedCornerShape(6.dp))
            .clickable(onClick = onClick)
            .padding(horizontal = 6.dp, vertical = 4.dp)
    ) {
        Text(label, color = StudioColors.TextPrimary, fontSize = 10.sp, fontWeight = FontWeight.Medium)
    }
}

@Composable
fun TogglePill(label: String, active: Boolean, activeColor: Color, onClick: () -> Unit) {
    Box(
        modifier = Modifier
            .size(width = 28.dp, height = 22.dp)
            .clip(RoundedCornerShape(5.dp))
            .background(if (active) activeColor else StudioColors.Background)
            .border(1.dp, if (active) activeColor else StudioColors.Border, RoundedCornerShape(5.dp))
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

private fun formatTime(sec: Double): String {
    val t = (sec * 10.0).toLong().coerceAtLeast(0L)
    return String.format(Locale.US, "%02d:%02d.%d", t / 600, (t / 10) % 60, t % 10)
}
