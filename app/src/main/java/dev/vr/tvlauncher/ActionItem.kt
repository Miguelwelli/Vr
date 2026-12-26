package dev.vr.tvlauncher

import android.content.Intent
import android.graphics.drawable.Drawable

/**
 * A non-app tile in the launcher (e.g. open system settings).
 */
data class ActionItem(
    val label: String,
    val icon: Drawable,
    val intent: Intent
)
