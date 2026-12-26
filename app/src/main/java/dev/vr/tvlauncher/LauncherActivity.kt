package dev.vr.tvlauncher

import android.os.Bundle
import androidx.fragment.app.FragmentActivity

/**
 * Host activity for the launcher. Registered as HOME + LEANBACK_LAUNCHER so it
 * can be chosen as the TV box's default home screen.
 */
class LauncherActivity : FragmentActivity() {
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        if (savedInstanceState == null) {
            supportFragmentManager.beginTransaction()
                .replace(android.R.id.content, MainFragment())
                .commitNow()
        }
    }
}
