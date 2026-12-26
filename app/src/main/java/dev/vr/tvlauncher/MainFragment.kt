package dev.vr.tvlauncher

import android.content.Intent
import android.os.Bundle
import android.os.Handler
import android.os.Looper
import android.provider.Settings
import android.widget.ImageView
import androidx.core.content.ContextCompat
import androidx.leanback.app.BrowseSupportFragment
import androidx.leanback.widget.ArrayObjectAdapter
import androidx.leanback.widget.HeaderItem
import androidx.leanback.widget.ListRow
import androidx.leanback.widget.ListRowPresenter
import androidx.leanback.widget.OnItemViewClickedListener
import androidx.leanback.widget.Row
import androidx.leanback.widget.RowPresenter
import java.text.SimpleDateFormat
import java.util.Date
import java.util.Locale

/**
 * The home screen. Shows a live clock as the title and two rows:
 * the installed apps and a few system shortcuts.
 */
class MainFragment : BrowseSupportFragment() {

    private lateinit var rowsAdapter: ArrayObjectAdapter
    private val handler = Handler(Looper.getMainLooper())
    private val clockFormat = SimpleDateFormat("HH:mm", Locale.getDefault())

    private val clockRunnable = object : Runnable {
        override fun run() {
            setTitle(clockFormat.format(Date()))
            handler.postDelayed(this, 30_000L)
        }
    }

    override fun onActivityCreated(savedInstanceState: Bundle?) {
        super.onActivityCreated(savedInstanceState)
        setupUi()
        loadRows()
        setupListeners()
        handler.post(clockRunnable)
    }

    override fun onDestroy() {
        handler.removeCallbacks(clockRunnable)
        super.onDestroy()
    }

    private fun setupUi() {
        setTitle(clockFormat.format(Date()))
        headersState = HEADERS_DISABLED
        brandColor = ContextCompat.getColor(requireContext(), R.color.bg_dark)
        setSearchAffordanceColor(ContextCompat.getColor(requireContext(), R.color.brand))
    }

    private fun loadRows() {
        rowsAdapter = ArrayObjectAdapter(ListRowPresenter())

        val appAdapter = ArrayObjectAdapter(AppCardPresenter())
        AppLoader(requireContext()).getLaunchableApps().forEach { appAdapter.add(it) }
        rowsAdapter.add(ListRow(HeaderItem(0, getString(R.string.row_apps)), appAdapter))

        val ctx = requireContext()
        val settingsAdapter = ArrayObjectAdapter(AppCardPresenter())
        settingsAdapter.add(
            ActionItem(
                getString(R.string.action_settings),
                ContextCompat.getDrawable(ctx, R.drawable.ic_settings)!!,
                Intent(Settings.ACTION_SETTINGS)
            )
        )
        settingsAdapter.add(
            ActionItem(
                getString(R.string.action_apps),
                ContextCompat.getDrawable(ctx, R.drawable.ic_apps)!!,
                Intent(Settings.ACTION_APPLICATION_SETTINGS)
            )
        )
        rowsAdapter.add(ListRow(HeaderItem(1, getString(R.string.row_settings)), settingsAdapter))

        adapter = rowsAdapter
    }

    private fun setupListeners() {
        onItemViewClickedListener = OnItemViewClickedListener { _, item, _, _ ->
            when (item) {
                is AppInfo -> launchApp(item)
                is ActionItem -> startActivity(item.intent)
            }
        }
    }

    private fun launchApp(app: AppInfo) {
        val pm = requireContext().packageManager
        val intent = pm.getLeanbackLaunchIntentForPackage(app.packageName)
            ?: pm.getLaunchIntentForPackage(app.packageName)
        intent?.let { startActivity(it) }
    }
}
