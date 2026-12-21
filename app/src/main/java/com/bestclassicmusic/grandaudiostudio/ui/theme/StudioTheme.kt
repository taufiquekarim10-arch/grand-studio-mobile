package com.bestclassicmusic.grandaudiostudio.ui.theme

import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.darkColorScheme
import androidx.compose.runtime.Composable
import androidx.compose.ui.graphics.Color

object StudioColors {
    val Background = Color(0xFF0B0E14)
    val SurfaceDark = Color(0xFF141923)
    val SurfaceCard = Color(0xFF1B2230)
    val Border = Color(0xFF283246)
    val GoldAccent = Color(0xFFE5A93C)
    val CyanAccent = Color(0xFF26D0CE)
    val RecordRed = Color(0xFFFF3B5C)
    val PlayGreen = Color(0xFF2CE59B)
    val SoloYellow = Color(0xFFFFC83D)
    val TextPrimary = Color(0xFFF3F6FA)
    val TextSecondary = Color(0xFF8E9BB0)

    val TrackPalette = listOf(
        Color(0xFF26D0CE),
        Color(0xFFE5A93C),
        Color(0xFF7B61FF),
        Color(0xFF2CE59B),
        Color(0xFFFF6B8B),
        Color(0xFF4CA6FF)
    )
}

private val DarkScheme = darkColorScheme(
    primary = StudioColors.GoldAccent,
    secondary = StudioColors.CyanAccent,
    background = StudioColors.Background,
    surface = StudioColors.SurfaceDark,
    onPrimary = Color.Black,
    onBackground = StudioColors.TextPrimary,
    onSurface = StudioColors.TextPrimary
)

@Composable
fun StudioTheme(content: @Composable () -> Unit) {
    MaterialTheme(
        colorScheme = DarkScheme,
        content = content
    )
}
