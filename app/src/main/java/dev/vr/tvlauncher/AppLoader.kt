package dev.vr.tvlauncher

import android.content.Context
import android.content.Intent
import android.content.pm.PackageManager
import java.util.Locale

/**
 * Lists the launchable apps installed on the device, in the order the system
 * reports them, sorted alphabetically by display name.
 */
class AppLoader(private val context: Context) {

    fun getLaunchableApps(): List<AppInfo> {
        val pm = context.packageManager
        val apps = mutableListOf<AppInfo>()

        // Prefer TV (leanback) launcher entries.
        val leanbackIntent = Intent(Intent.ACTION_MAIN).apply {
            addCategory(Intent.CATEGORY_LEANBACK_LAUNCHER)
        }
        for (resolve in pm.queryIntentActivities(leanbackIntent, 0)) {
            val activityInfo = resolve.activityInfo ?: continue
            apps.add(
                AppInfo(
                    name = resolve.loadLabel(pm).toString(),
                    packageName = activityInfo.packageName,
                    className = activityInfo.name,
                    icon = resolve.loadIcon(pm)
                )
            )
        }

        // Fallback for boxes whose apps only declare a normal launcher entry.
        if (apps.isEmpty()) {
            val launcherIntent = Intent(Intent.ACTION_MAIN).apply {
                addCategory(Intent.CATEGORY_LAUNCHER)
            }
            for (resolve in pm.queryIntentActivities(launcherIntent, 0)) {
                val activityInfo = resolve.activityInfo ?: continue
                if (activityInfo.packageName == context.packageName) continue
                apps.add(
                    AppInfo(
                        name = resolve.loadLabel(pm).toString(),
                        packageName = activityInfo.packageName,
                        className = activityInfo.name,
                        icon = resolve.loadIcon(pm)
                    )
                )
            }
        }

        apps.removeAll { it.packageName == context.packageName }
        apps.sortBy { it.name.lowercase(Locale.getDefault()) }
        return apps
    }
}
