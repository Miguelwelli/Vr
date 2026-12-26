package dev.vr.tvlauncher

import android.view.ViewGroup
import android.widget.ImageView
import androidx.leanback.widget.ImageCardView
import androidx.leanback.widget.Presenter

/**
 * Renders [AppInfo] and [ActionItem] tiles inside a BrowseFragment row.
 */
class AppCardPresenter : Presenter() {

    companion object {
        private const val CARD_WIDTH = 160
        private const val CARD_HEIGHT = 160
    }

    override fun onCreateViewHolder(parent: ViewGroup): ViewHolder {
        val ctx = parent.context
        val cardView = ImageCardView(ctx).apply {
            isFocusable = true
            isFocusableInTouchMode = true
            setBackgroundColor(androidx.core.content.ContextCompat.getColor(ctx, R.color.card_bg))
            setInfoAreaBackgroundColor(androidx.core.content.ContextCompat.getColor(ctx, R.color.card_bg))
        }
        return ViewHolder(cardView)
    }

    override fun onBindViewHolder(viewHolder: ViewHolder, item: Any?) {
        val cardView = viewHolder.view as ImageCardView
        when (item) {
            is AppInfo -> {
                cardView.titleText = item.name
                cardView.mainImage = item.icon
            }
            is ActionItem -> {
                cardView.titleText = item.label
                cardView.mainImage = item.icon
            }
        }
        cardView.setMainImageDimensions(CARD_WIDTH, CARD_HEIGHT)
        cardView.setMainImageScaleType(ImageView.ScaleType.CENTER_INSIDE)
    }

    override fun onUnbindViewHolder(viewHolder: ViewHolder) {
        val cardView = viewHolder.view as ImageCardView
        cardView.mainImage = null
    }
}
