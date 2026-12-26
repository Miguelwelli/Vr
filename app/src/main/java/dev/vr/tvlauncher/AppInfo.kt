package dev.vr.tvlauncher

import android.graphics.drawable.Drawable

/**
 * A launchable app discovered on the TV box.
 */
data class AppInfo(
    val name: String,
    val packageName: String,
    val className: String,
    val icon: Drawable
)
