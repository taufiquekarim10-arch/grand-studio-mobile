package com.bestclassicmusic.grandaudiostudio.ui

import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.layout.*
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.verticalScroll
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.filled.Save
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
import kotlin.math.log10
import kotlin.math.max

@Composable
fun MasterView(
    state: StudioUiState,
    viewModel: StudioViewModel
) {
    val m = state.master

    Column(
        modifier = Modifier
            .fillMaxSize()
            .verticalScroll(rememberScrollState()),
        verticalArrangement = Arrangement.spacedBy(10.dp)
    ) {
        Surface(
            color = StudioColors.SurfaceCard,
            shape = RoundedCornerShape(12.dp),
            modifier = Modifier
                .fillMaxWidth()
                .border(1.dp, StudioColors.GoldAccent.copy(alpha = 0.5f), RoundedCornerShape(12.dp))
        ) {
            Column(modifier = Modifier.padding(12.dp), verticalArrangement = Arrangement.spacedBy(8.dp)) {
                Text("MASTERING METERS", color = StudioColors.GoldAccent, fontWeight = FontWeight.Bold, fontSize = 13.sp)

                MeterRow("Peak L", state.masterPeakL, StudioColors.PlayGreen)
                MeterRow("Peak R", state.masterPeakR, StudioColors.PlayGreen)
                MeterRow("RMS L", state.masterRmsL, StudioColors.CyanAccent)
                MeterRow("RMS R", state.masterRmsR, StudioColors.CyanAccent)

                Row(
                    modifier = Modifier.fillMaxWidth(),
                    horizontalArrangement = Arrangement.SpaceBetween
                ) {
                    Text(
                        text = "Limiter GR: -${String.format(Locale.US, "%.1f", state.masterGrDb)} dB",
                        color = if (state.masterGrDb > 2f) StudioColors.RecordRed else StudioColors.SoloYellow,
                        fontFamily = FontFamily.Monospace,
                        fontSize = 12.sp
                    )
                    Text(
                        text = "Phase Corr: ${String.format(Locale.US, "%+.2f", state.stereoCorr)}",
                        color = if (state.stereoCorr >= 0f) StudioColors.CyanAccent else StudioColors.RecordRed,
                        fontFamily = FontFamily.Monospace,
                        fontSize = 12.sp
                    )
                }
            }
        }

        FxCard(
            title = "Master Bus 3-Band EQ",
            enabled = m.eqEnabled,
            accent = StudioColors.GoldAccent,
            onToggle = { viewModel.updateMasterSettings(m.copy(eqEnabled = it)) }
        ) {
            LabeledSlider("Low", m.eqLowDb, -12f..12f, "${String.format(Locale.US, "%+.1f", m.eqLowDb)} dB", StudioColors.GoldAccent) {
                viewModel.updateMasterSettings(m.copy(eqLowDb = it))
            }
            LabeledSlider("Mid", m.eqMidDb, -12f..12f, "${String.format(Locale.US, "%+.1f", m.eqMidDb)} dB", StudioColors.GoldAccent) {
                viewModel.updateMasterSettings(m.copy(eqMidDb = it))
            }
            LabeledSlider("High", m.eqHighDb, -12f..12f, "${String.format(Locale.US, "%+.1f", m.eqHighDb)} dB", StudioColors.GoldAccent) {
                viewModel.updateMasterSettings(m.copy(eqHighDb = it))
            }
        }

        FxCard(
            title = "Master Brickwall Limiter",
            enabled = m.limiterEnabled,
            accent = StudioColors.CyanAccent,
            onToggle = { viewModel.updateMasterSettings(m.copy(limiterEnabled = it)) }
        ) {
            LabeledSlider("Input Drive", m.driveDb, -6f..12f, "${String.format(Locale.US, "%+.1f", m.driveDb)} dB", StudioColors.CyanAccent) {
                viewModel.updateMasterSettings(m.copy(driveDb = it))
            }
            LabeledSlider("Ceiling", m.ceilingDb, -6f..-0.1f, "${String.format(Locale.US, "%.1f", m.ceilingDb)} dB", StudioColors.CyanAccent) {
                viewModel.updateMasterSettings(m.copy(ceilingDb = it))
            }
        }

        Button(
            onClick = { viewModel.exportWav() },
            colors = ButtonDefaults.buttonColors(containerColor = StudioColors.GoldAccent, contentColor = Color.Black),
            shape = RoundedCornerShape(10.dp),
            modifier = Modifier
                .fillMaxWidth()
                .height(48.dp)
        ) {
            Icon(Icons.Default.Save, contentDescription = null)
            Spacer(Modifier.width(8.dp))
            Text("EXPORT MASTER WAV (16-BIT STEREO)", fontWeight = FontWeight.Bold, fontSize = 13.sp)
        }
    }
}

@Composable
private fun MeterRow(label: String, level: Float, barColor: Color) {
    val db = 20f * log10(max(level, 1e-4f))
    Row(verticalAlignment = Alignment.CenterVertically, modifier = Modifier.fillMaxWidth()) {
        Text(label, color = StudioColors.TextSecondary, fontSize = 11.sp, modifier = Modifier.width(52.dp))
        Box(
            modifier = Modifier
                .weight(1f)
                .height(8.dp)
                .clip(RoundedCornerShape(4.dp))
                .background(StudioColors.Background)
        ) {
            Box(
                modifier = Modifier
                    .fillMaxHeight()
                    .fillMaxWidth(level.coerceIn(0f, 1f))
                    .background(if (level > 0.94f) StudioColors.RecordRed else barColor)
            )
        }
        Spacer(Modifier.width(8.dp))
        Text(
            text = String.format(Locale.US, "%5.1f dB", db),
            color = StudioColors.TextPrimary,
            fontFamily = FontFamily.Monospace,
            fontSize = 10.sp,
            modifier = Modifier.width(56.dp)
        )
    }
}
