package br.com.miguel.liquidtv;

import android.content.Context;
import android.graphics.drawable.Drawable;
import android.view.Gravity;
import android.view.View;
import android.view.ViewGroup;
import android.widget.FrameLayout;
import android.widget.ImageView;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;

import java.util.List;

/** All-apps grid with Liquid Glass tiles. */
public class AppsScreen extends BaseScreen {

    private LinearLayout gridHolder;
    private View firstTile;
    private boolean built = false;

    public AppsScreen(Context ctx) {
        super(ctx);
        setBackgroundColor(0x00000000);
    }

    public void bindActivity(MainActivity a) {
        buildChrome(a);
    }

    private void buildChrome(final MainActivity a) {
        TextView title = text("Aplicativos", Fx.WHITE, 0.034f, true);
        title.setTypeface(android.graphics.Typeface.create("sans-serif-medium",
                android.graphics.Typeface.BOLD));
        addAt(title, 0.050f, 0.048f, 0.5f, 0.075f);

        // clock pill
        FrameLayout pill = new FrameLayout(getContext());
        pill.setBackground(Fx.glassFor(pill, 999f));
        LinearLayout row = new LinearLayout(getContext());
        row.setOrientation(LinearLayout.HORIZONTAL);
        row.setGravity(Gravity.CENTER);
        IconView wifi = new IconView(getContext(), IconView.WIFI);
        int ip = Math.round(Fx.dp(getContext(), 24f));
        wifi.setLayoutParams(new LinearLayout.LayoutParams(ip, ip));
        row.addView(wifi);
        TextView clock = text("12:32", Fx.WHITE, 0.017f, true);
        LinearLayout.LayoutParams clp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        clp.leftMargin = Math.round(Fx.dp(getContext(), 12f));
        clock.setLayoutParams(clp);
        row.addView(clock);
        pill.addView(row);
        addAt(pill, 0.843f, 0.045f, 0.112f, 0.078f);
        a.registerClock(clock);

        // subtitle
        subtitle = text("", Fx.TEXT_SECONDARY, 0.015f, false);
        addAt(subtitle, 0.050f, 0.128f, 0.6f, 0.040f);

        ScrollView scroll = new ScrollView(getContext());
        scroll.setFillViewport(true);
        gridHolder = new LinearLayout(getContext());
        gridHolder.setOrientation(LinearLayout.VERTICAL);
        int pad = Math.round(Fx.dp(getContext(), 18f));
        gridHolder.setPadding(pad, pad, pad, pad);
        scroll.addView(gridHolder);
        addAt(scroll, 0.040f, 0.185f, 0.920f, 0.760f);
        built = true;
        rebuild(a);
    }
    private TextView subtitle;

    public void rebuild(final MainActivity a) {
        if (!built || gridHolder == null) return;
        gridHolder.removeAllViews();
        firstTile = null;
        List<MainActivity.AppEntry> apps = a.getLaunchableApps();
        if (subtitle != null) {
            subtitle.setText(apps.size() + (apps.size() == 1 ? " aplicativo instalado" : " aplicativos instalados"));
        }
        if (apps.isEmpty()) {
            TextView empty = text("Nenhum aplicativo encontrado", Fx.TEXT_SECONDARY, 0.018f, false);
            empty.setGravity(Gravity.CENTER);
            gridHolder.addView(empty);
            return;
        }
        int cols = 6;
        LinearLayout currentRow = null;
        int gap = Math.round(Fx.dp(getContext(), 16f));
        for (int i = 0; i < apps.size(); i++) {
            if (i % cols == 0) {
                currentRow = new LinearLayout(getContext());
                currentRow.setOrientation(LinearLayout.HORIZONTAL);
                LinearLayout.LayoutParams rlp = new LinearLayout.LayoutParams(
                        ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
                if (i > 0) rlp.topMargin = gap;
                currentRow.setLayoutParams(rlp);
                gridHolder.addView(currentRow);
            }
            final MainActivity.AppEntry app = apps.get(i);
            View tile = makeTile(app);
            LinearLayout.LayoutParams tlp = new LinearLayout.LayoutParams(0,
                    Math.round(Fx.dp(getContext(), 150f)), 1f);
            if (i % cols > 0) tlp.leftMargin = gap;
            tile.setLayoutParams(tlp);
            tile.setOnClickListener(new View.OnClickListener() {
                @Override public void onClick(View v) { a.launchPackage(app.pkg); }
            });
            currentRow.addView(tile);
            if (firstTile == null) firstTile = tile;
        }
    }

    private View makeTile(MainActivity.AppEntry app) {
        FrameLayout tile = new FrameLayout(getContext());
        tile.setFocusable(true);
        tile.setBackground(Fx.glassFor(tile, 24f));
        Fx.softShadow(tile, 24f);
        Fx.focusFx(tile, 1.07f);

        LinearLayout col = new LinearLayout(getContext());
        col.setOrientation(LinearLayout.VERTICAL);
        col.setGravity(Gravity.CENTER_HORIZONTAL);
        int pad = Math.round(Fx.dp(getContext(), 16f));
        col.setPadding(pad, pad, pad, pad);

        ImageView iv = new ImageView(getContext());
        Drawable d = app.icon;
        if (d != null) {
            iv.setImageDrawable(d);
        }
        int isz = Math.round(Fx.dp(getContext(), 58f));
        iv.setLayoutParams(new LinearLayout.LayoutParams(isz, isz));
        col.addView(iv);

        TextView label = text(app.label, Fx.WHITE, 0.0098f, false);
        label.setGravity(Gravity.CENTER);
        label.setMaxLines(2);
        label.setEllipsize(android.text.TextUtils.TruncateAt.END);
        LinearLayout.LayoutParams llp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        llp.topMargin = Math.round(Fx.dp(getContext(), 10f));
        label.setLayoutParams(llp);
        col.addView(label);

        tile.addView(col);
        return tile;
    }

    @Override public void onShow() {
        if (firstTile != null) {
            final View t = firstTile;
            t.post(new Runnable() {
                @Override public void run() { t.requestFocus(); }
            });
        }
        if (gridHolder != null) Fx.fadeScaleIn(gridHolder, 380);
    }
}
