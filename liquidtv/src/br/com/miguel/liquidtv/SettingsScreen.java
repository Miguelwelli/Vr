package br.com.miguel.liquidtv;

import android.bluetooth.BluetoothAdapter;
import android.content.Context;
import android.content.Intent;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.RectF;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.media.AudioManager;
import android.net.wifi.WifiInfo;
import android.net.wifi.WifiManager;
import android.os.Build;
import android.provider.Settings;
import android.view.Gravity;
import android.view.View;
import android.view.ViewGroup;
import android.widget.FrameLayout;
import android.widget.ImageView;
import android.widget.LinearLayout;
import android.widget.TextView;

import java.net.InetAddress;
import java.net.NetworkInterface;
import java.util.Collections;
import java.util.List;

/** "Configurações" — two-panel Liquid Glass settings, iOS style. */
public class SettingsScreen extends BaseScreen {

    private static final int[] ICONS = {
            IconView.WIFI, IconView.BLUETOOTH, IconView.IMAGE, IconView.SPEAKER,
            IconView.GRID, IconView.PERSON, IconView.MOON, IconView.INFO};
    private static final String[] LABELS = {
            "Rede e internet", "Bluetooth", "Tela e papel de parede", "Som",
            "Aplicativos", "Perfis", "Tela de descanso", "Sobre"};

    private FrameLayout rightBody;
    private LinearLayout menuBox;
    private final View[] menuItems = new View[LABELS.length];
    private final IconView[] menuIcons = new IconView[LABELS.length];
    private final TextView[] menuTexts = new TextView[LABELS.length];
    private int selected = -1;

    public SettingsScreen(Context ctx) {
        super(ctx);
        buildChrome();
    }

    private void buildChrome() {
        // title
        TextView title = text("Configurações", Fx.WHITE, 0.038f, true);
        title.setTypeface(Typeface.create("sans-serif-medium", Typeface.BOLD));
        addAt(title, 0.045f, 0.050f, 0.6f, 0.085f);

        // clock pill
        FrameLayout pill = new FrameLayout(getContext());
        pill.setBackground(Fx.glassFor(pill, 999f));
        Fx.softShadow(pill, 999f);
        LinearLayout prow = new LinearLayout(getContext());
        prow.setOrientation(LinearLayout.HORIZONTAL);
        prow.setGravity(Gravity.CENTER);
        IconView wifi = new IconView(getContext(), IconView.WIFI);
        int ip = Math.round(Fx.dp(getContext(), 24f));
        wifi.setLayoutParams(new LinearLayout.LayoutParams(ip, ip));
        prow.addView(wifi);
        TextView clock = text("12:32", Fx.WHITE, 0.017f, true);
        LinearLayout.LayoutParams clp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        clp.leftMargin = Math.round(Fx.dp(getContext(), 12f));
        clock.setLayoutParams(clp);
        prow.addView(clock);
        pill.addView(prow);
        addAt(pill, 0.843f, 0.045f, 0.112f, 0.078f);
        pendingClock = clock;

        // left panel
        FrameLayout leftPanel = new FrameLayout(getContext());
        leftPanel.setBackground(Fx.glassFor(leftPanel, 26f));
        Fx.softShadow(leftPanel, 26f);
        menuBox = new LinearLayout(getContext());
        menuBox.setOrientation(LinearLayout.VERTICAL);
        int mp = Math.round(Fx.dp(getContext(), 12f));
        menuBox.setPadding(mp, mp, mp, mp);
        leftPanel.addView(menuBox);
        addAt(leftPanel, 0.053f, 0.200f, 0.283f, 0.735f);

        // right panel
        FrameLayout rightPanel = new FrameLayout(getContext());
        rightPanel.setBackground(Fx.glassFor(rightPanel, 26f));
        Fx.softShadow(rightPanel, 26f);
        rightBody = new FrameLayout(getContext());
        int rp = Math.round(Fx.dp(getContext(), 26f));
        rightBody.setPadding(rp, rp, rp, rp);
        rightPanel.addView(rightBody);
        addAt(rightPanel, 0.362f, 0.200f, 0.454f, 0.735f);

        buildMenuItems();
        selectSection(0, false);
    }
    private TextView pendingClock;

    public void bindActivity(MainActivity a) {
        if (pendingClock != null) a.registerClock(pendingClock);
    }

    // ---------------- left menu ----------------
    private void buildMenuItems() {
        for (int i = 0; i < LABELS.length; i++) {
            final int idx = i;
            FrameLayout item = new FrameLayout(getContext());
            item.setFocusable(true);
            LinearLayout row = new LinearLayout(getContext());
            row.setOrientation(LinearLayout.HORIZONTAL);
            row.setGravity(Gravity.CENTER_VERTICAL);
            int hp = Math.round(Fx.dp(getContext(), 16f));
            row.setPadding(hp, 0, hp, 0);
            IconView iv = new IconView(getContext(), ICONS[i]);
            iv.setIconColor(Fx.WHITE);
            int isz = Math.round(Fx.dp(getContext(), 26f));
            iv.setLayoutParams(new LinearLayout.LayoutParams(isz, isz));
            row.addView(iv);
            TextView tv = text(LABELS[i], Fx.WHITE, 0.0175f, false);
            tv.setTypeface(Typeface.create("sans-serif-medium", Typeface.NORMAL));
            LinearLayout.LayoutParams tlp = new LinearLayout.LayoutParams(
                    ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT);
            tlp.leftMargin = Math.round(Fx.dp(getContext(), 14f));
            tv.setLayoutParams(tlp);
            row.addView(tv);
            item.addView(row);
            LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(
                    ViewGroup.LayoutParams.MATCH_PARENT, 0, 1f);
            if (i > 0) lp.topMargin = Math.round(Fx.dp(getContext(), 4f));
            item.setLayoutParams(lp);
            item.setOnFocusChangeListener(new View.OnFocusChangeListener() {
                @Override public void onFocusChange(View v, boolean focused) {
                    if (focused && selected != idx) selectSection(idx, true);
                    Fx.springScale(v, focused ? 1.03f : 1.0f);
                }
            });
            item.setOnClickListener(new View.OnClickListener() {
                @Override public void onClick(View v) { selectSection(idx, true); }
            });
            menuBox.addView(item);
            menuItems[i] = item;
            menuIcons[i] = iv;
            menuTexts[i] = tv;
        }
    }

    private GradientDrawable selectedPill() {
        GradientDrawable g = new GradientDrawable();
        g.setShape(GradientDrawable.RECTANGLE);
        g.setCornerRadius(Fx.dp(getContext(), 18f));
        g.setColors(new int[]{0xFFFFFFFF, 0xFFEDEDF2});
        g.setGradientType(GradientDrawable.LINEAR_GRADIENT);
        g.setOrientation(GradientDrawable.Orientation.TOP_BOTTOM);
        return g;
    }

    private void selectSection(int idx, boolean animate) {
        selected = idx;
        for (int i = 0; i < LABELS.length; i++) {
            boolean sel = (i == idx);
            menuItems[i].setBackground(sel ? selectedPill() : null);
            if (menuItems[i].getBackground() == null) {
                menuItems[i].setBackgroundColor(0x00000000);
            }
            menuIcons[i].setIconColor(sel ? 0xFF111318 : Fx.WHITE);
            menuTexts[i].setTextColor(sel ? 0xFF111318 : Fx.WHITE);
        }
        rightBody.removeAllViews();
        View content = buildSection(idx);
        if (content != null) rightBody.addView(content);
        if (animate && content != null) Fx.fadeScaleIn(content, 340);
    }

    // ---------------- section builders ----------------
    private View buildSection(int idx) {
        switch (idx) {
            case 0: return sectionNetwork();
            case 1: return sectionBluetooth();
            case 2: return sectionWallpaper();
            case 3: return sectionSound();
            case 4: return sectionApps();
            case 5: return sectionProfiles();
            case 6: return sectionScreensaver();
            default: return sectionAbout();
        }
    }

    private LinearLayout sectionRoot() {
        LinearLayout col = new LinearLayout(getContext());
        col.setOrientation(LinearLayout.VERTICAL);
        col.setLayoutParams(new FrameLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));
        return col;
    }

    private TextView heading(String s) {
        TextView tv = text(s, Fx.WHITE, 0.030f, true);
        tv.setTypeface(Typeface.create("sans-serif-medium", Typeface.BOLD));
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        lp.bottomMargin = Math.round(Fx.dp(getContext(), 20f));
        tv.setLayoutParams(lp);
        return tv;
    }

    private FrameLayout listRow() {
        FrameLayout row = new FrameLayout(getContext());
        row.setFocusable(true);
        row.setBackground(Fx.glassFor(row, 18f));
        row.setPadding(Math.round(Fx.dp(getContext(), 18f)),
                Math.round(Fx.dp(getContext(), 16f)),
                Math.round(Fx.dp(getContext(), 18f)),
                Math.round(Fx.dp(getContext(), 16f)));
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        lp.bottomMargin = Math.round(Fx.dp(getContext(), 12f));
        row.setLayoutParams(lp);
        Fx.focusFx(row, 1.04f);
        return row;
    }

    private LinearLayout rowInner(FrameLayout row) {
        LinearLayout inner = new LinearLayout(getContext());
        inner.setOrientation(LinearLayout.HORIZONTAL);
        inner.setGravity(Gravity.CENTER_VERTICAL);
        row.addView(inner, new FrameLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT));
        return inner;
    }

    private IconView rowIcon(LinearLayout inner, int type, float sizeDp) {
        IconView iv = new IconView(getContext(), type);
        iv.setIconColor(Fx.WHITE);
        int px = Math.round(Fx.dp(getContext(), sizeDp));
        iv.setLayoutParams(new LinearLayout.LayoutParams(px, px));
        inner.addView(iv);
        return iv;
    }

    private TextView rowLabel(LinearLayout inner, String s, int color, float frac, boolean bold) {
        TextView tv = text(s, color, frac, bold);
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        lp.leftMargin = Math.round(Fx.dp(getContext(), 14f));
        tv.setLayoutParams(lp);
        inner.addView(tv);
        return tv;
    }

    private View spacerFlex(LinearLayout inner) {
        View sp = new View(getContext());
        sp.setLayoutParams(new LinearLayout.LayoutParams(0, 1, 1f));
        inner.addView(sp);
        return sp;
    }

    private TextView rightText(LinearLayout inner, String s, int color, float frac) {
        TextView tv = text(s, color, frac, false);
        tv.setLayoutParams(new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT));
        inner.addView(tv);
        return tv;
    }

    // ---- network ----
    private View sectionNetwork() {
        LinearLayout col = sectionRoot();
        col.addView(heading("Rede e internet"));

        boolean wifiOn = isWifiEnabled();
        String ssid = wifiSsid();
        String ip = ipAddress();

        FrameLayout wifiRow = listRow();
        LinearLayout wi = rowInner(wifiRow);
        // wifi badge circle
        FrameLayout badge = new FrameLayout(getContext());
        int bsz = Math.round(Fx.dp(getContext(), 40f));
        badge.setLayoutParams(new LinearLayout.LayoutParams(bsz, bsz));
        badge.setBackground(Fx.glassFor(badge, 999f));
        IconView wiv = new IconView(getContext(), IconView.WIFI);
        wiv.setIconColor(Fx.WHITE);
        int wpx = Math.round(Fx.dp(getContext(), 22f));
        FrameLayout.LayoutParams wlp = new FrameLayout.LayoutParams(wpx, wpx);
        wlp.gravity = Gravity.CENTER;
        wiv.setLayoutParams(wlp);
        badge.addView(wiv);
        wi.addView(badge);
        rowLabel(wi, "Wi-Fi", Fx.WHITE, 0.021f, true);
        spacerFlex(wi);
        // green dot + state
        View dot = new View(getContext());
        int dsz = Math.round(Fx.dp(getContext(), 10f));
        dot.setLayoutParams(new LinearLayout.LayoutParams(dsz, dsz));
        dot.setBackground(Fx.solidRound(wifiOn ? Fx.GREEN : 0xFF8E8E93, 999f, getContext()));
        wi.addView(dot);
        TextView state = rightText(wi, wifiOn ? "Conectado" : "Desligado", Fx.WHITE, 0.017f);
        LinearLayout.LayoutParams stlp = (LinearLayout.LayoutParams) state.getLayoutParams();
        if (stlp != null) stlp.leftMargin = Math.round(Fx.dp(getContext(), 9f));
        wifiRow.setOnClickListener(new View.OnClickListener() {
            @Override public void onClick(View v) { openSystem(wifiOnIntent()); }
        });
        col.addView(wifiRow);

        // current network
        FrameLayout netRow = listRow();
        LinearLayout ni = rowInner(netRow);
        rowLabel(ni, ssid != null ? ssid : "Minha rede", Fx.WHITE, 0.018f, true);
        spacerFlex(ni);
        rightText(ni, wifiOn ? signalText() : "—", Fx.TEXT_SECONDARY, 0.016f);
        IconView swifi = new IconView(getContext(), IconView.WIFI);
        swifi.setIconColor(Fx.TEXT_SECONDARY);
        int spx = Math.round(Fx.dp(getContext(), 20f));
        LinearLayout.LayoutParams slp = new LinearLayout.LayoutParams(spx, spx);
        slp.leftMargin = Math.round(Fx.dp(getContext(), 8f));
        swifi.setLayoutParams(slp);
        ni.addView(swifi);
        col.addView(netRow);

        // add network
        FrameLayout addRow = listRow();
        LinearLayout ai = rowInner(addRow);
        rowIcon(ai, IconView.PLUS, 24f);
        rowLabel(ai, "Adicionar rede", Fx.WHITE, 0.018f, true);
        spacerFlex(ai);
        IconView chev = new IconView(getContext(), IconView.CHEVRON_R);
        chev.setIconColor(Fx.TEXT_TERTIARY);
        chev.setLayoutParams(new LinearLayout.LayoutParams(spx, spx));
        ai.addView(chev);
        addRow.setOnClickListener(new View.OnClickListener() {
            @Override public void onClick(View v) { openSystem(wifiOnIntent()); }
        });
        col.addView(addRow);

        // IP
        LinearLayout ipRow = new LinearLayout(getContext());
        ipRow.setOrientation(LinearLayout.HORIZONTAL);
        LinearLayout.LayoutParams iplp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        iplp.topMargin = Math.round(Fx.dp(getContext(), 26f));
        ipRow.setLayoutParams(iplp);
        TextView ipLabel = text("Endereço IP", Fx.TEXT_SECONDARY, 0.016f, false);
        ipRow.addView(ipLabel);
        spacerFlex(ipRow);
        TextView ipValue = text(ip != null ? ip : "—", Fx.WHITE, 0.016f, false);
        ipRow.addView(ipValue);
        col.addView(ipRow);

        return col;
    }

    private Intent wifiOnIntent() {
        return new Intent(Settings.ACTION_WIFI_SETTINGS);
    }

    // ---- bluetooth ----
    private View sectionBluetooth() {
        LinearLayout col = sectionRoot();
        col.addView(heading("Bluetooth"));
        String stateTxt = "Indisponível";
        try {
            BluetoothAdapter ad = BluetoothAdapter.getDefaultAdapter();
            if (ad != null) stateTxt = ad.isEnabled() ? "Ligado" : "Desligado";
        } catch (Throwable ignored) {}
        FrameLayout row = listRow();
        LinearLayout inner = rowInner(row);
        rowIcon(inner, IconView.BLUETOOTH, 24f);
        rowLabel(inner, "Bluetooth", Fx.WHITE, 0.019f, true);
        spacerFlex(inner);
        rightText(inner, stateTxt, Fx.TEXT_SECONDARY, 0.016f);
        row.setOnClickListener(new View.OnClickListener() {
            @Override public void onClick(View v) {
                openSystem(new Intent(Settings.ACTION_BLUETOOTH_SETTINGS));
            }
        });
        col.addView(row);

        TextView hint = text("Conecte controles, teclados e fones para uma experiência completa.",
                Fx.TEXT_SECONDARY, 0.0145f, false);
        hint.setPadding(0, Math.round(Fx.dp(getContext(), 8f)), 0, 0);
        col.addView(hint);
        return col;
    }

    // ---- wallpaper ----
    private View sectionWallpaper() {
        LinearLayout col = sectionRoot();
        col.addView(heading("Tela e papel de parede"));
        LinearLayout row = new LinearLayout(getContext());
        row.setOrientation(LinearLayout.HORIZONTAL);
        final String[] names = {"Pôr do sol nas montanhas", "Noite estrelada"};
        final String[] files = {"wp_sunset.jpg", "wp_night.jpg"};
        int cur = Store.wallpaper(getContext());
        for (int i = 0; i < files.length; i++) {
            final int idx = i;
            FrameLayout tile = new FrameLayout(getContext());
            tile.setFocusable(true);
            int tw = Math.round(Fx.dp(getContext(), 250f));
            int th = Math.round(Fx.dp(getContext(), 150f));
            LinearLayout.LayoutParams tlp = new LinearLayout.LayoutParams(tw, th);
            if (i > 0) tlp.leftMargin = Math.round(Fx.dp(getContext(), 16f));
            tile.setLayoutParams(tlp);
            ImageView iv = new ImageView(getContext());
            iv.setImageBitmap(Fx.assetBitmapFit(getContext(), files[i], 500, 300));
            iv.setScaleType(ImageView.ScaleType.CENTER_CROP);
            iv.setLayoutParams(new FrameLayout.LayoutParams(
                    ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));
            tile.addView(iv);
            tile.setOutlineProvider(new android.view.ViewOutlineProvider() {
                @Override public void getOutline(View v, android.graphics.Outline o) {
                    o.setRoundRect(0, 0, v.getWidth(), v.getHeight(), Fx.dp(v, 18f));
                }
            });
            tile.setClipToOutline(true);
            Fx.focusFx(tile, 1.05f);
            if (tile.getBackground() == null) {
                if (Build.VERSION.SDK_INT >= 23) tile.setForeground(wallpaperRing(idx == cur));
            }
            // label under tile handled via caption below? use foreground ring only
            tile.setOnClickListener(new View.OnClickListener() {
                @Override public void onClick(View v) {
                    Store.setWallpaper(getContext(), idx);
                    if (activity != null) {
                        activity.setWallpaper(idx);
                        activity.toast(names[idx] + " aplicado");
                    }
                }
            });
            // caption
            LinearLayout wrap = new LinearLayout(getContext());
            wrap.setOrientation(LinearLayout.VERTICAL);
            wrap.setLayoutParams(tlp);
            tile.setLayoutParams(new LinearLayout.LayoutParams(
                    ViewGroup.LayoutParams.MATCH_PARENT, th));
            wrap.addView(tile);
            TextView cap = text(names[i], Fx.TEXT_SECONDARY, 0.014f, false);
            LinearLayout.LayoutParams clp = (LinearLayout.LayoutParams) cap.getLayoutParams();
            if (clp == null) {
                clp = new LinearLayout.LayoutParams(ViewGroup.LayoutParams.WRAP_CONTENT,
                        ViewGroup.LayoutParams.WRAP_CONTENT);
            }
            clp.topMargin = Math.round(Fx.dp(getContext(), 10f));
            cap.setLayoutParams(clp);
            wrap.addView(cap);
            row.addView(wrap);
        }
        col.addView(row);
        return col;
    }

    private android.graphics.drawable.Drawable wallpaperRing(boolean active) {
        GradientDrawable g = new GradientDrawable();
        g.setShape(GradientDrawable.RECTANGLE);
        g.setCornerRadius(Fx.dp(getContext(), 18f));
        if (active) {
            g.setStroke(Math.max(2, Math.round(Fx.dp(getContext(), 3f))), 0xFFFFFFFF);
        }
        return g;
    }

    // ---- sound ----
    private View sectionSound() {
        LinearLayout col = sectionRoot();
        col.addView(heading("Som"));
        final AudioManager am = (AudioManager) getContext().getSystemService(Context.AUDIO_SERVICE);
        final VolumeBar bar = new VolumeBar(getContext());

        FrameLayout row = listRow();
        LinearLayout inner = rowInner(row);
        rowIcon(inner, IconView.SPEAKER, 24f);
        rowLabel(inner, "Volume de mídia", Fx.WHITE, 0.018f, true);
        spacerFlex(inner);
        bar.setLayoutParams(new LinearLayout.LayoutParams(
                Math.round(Fx.dp(getContext(), 220f)), Math.round(Fx.dp(getContext(), 26f))));
        inner.addView(bar);
        col.addView(row);

        LinearLayout btns = new LinearLayout(getContext());
        btns.setOrientation(LinearLayout.HORIZONTAL);
        LinearLayout.LayoutParams blp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        blp.topMargin = Math.round(Fx.dp(getContext(), 10f));
        btns.setLayoutParams(blp);

        FrameLayout minus = roundGlassBtn(IconView.MINUS, 56f, 24f);
        minus.setOnClickListener(new View.OnClickListener() {
            @Override public void onClick(View v) { adjustVolume(am, bar, -1); }
        });
        btns.addView(minus);
        FrameLayout plus = roundGlassBtn(IconView.PLUS, 56f, 24f);
        LinearLayout.LayoutParams plp = (LinearLayout.LayoutParams) plus.getLayoutParams();
        if (plp != null) plp.leftMargin = Math.round(Fx.dp(getContext(), 12f));
        plus.setOnClickListener(new View.OnClickListener() {
            @Override public void onClick(View v) { adjustVolume(am, bar, 1); }
        });
        btns.addView(plus);
        col.addView(btns);
        bar.refresh(am);
        return col;
    }

    private void adjustVolume(AudioManager am, VolumeBar bar, int delta) {
        try {
            if (am == null) return;
            int max = am.getStreamMaxVolume(AudioManager.STREAM_MUSIC);
            int cur = am.getStreamVolume(AudioManager.STREAM_MUSIC);
            int nw = Math.max(0, Math.min(max, cur + delta));
            am.setStreamVolume(AudioManager.STREAM_MUSIC, nw, AudioManager.FLAG_SHOW_UI);
            bar.refresh(am);
        } catch (Throwable ignored) {}
    }

    private FrameLayout roundGlassBtn(int type, float sizeDp, float iconDp) {
        FrameLayout b = new FrameLayout(getContext());
        int px = Math.round(Fx.dp(getContext(), sizeDp));
        b.setLayoutParams(new LinearLayout.LayoutParams(px, px));
        b.setBackground(Fx.glassFor(b, sizeDp / 2f));
        b.setFocusable(true);
        IconView iv = new IconView(getContext(), type);
        iv.setIconColor(Fx.WHITE);
        int ip = Math.round(Fx.dp(getContext(), iconDp));
        FrameLayout.LayoutParams lp = new FrameLayout.LayoutParams(ip, ip);
        lp.gravity = Gravity.CENTER;
        iv.setLayoutParams(lp);
        b.addView(iv);
        Fx.focusFx(b, 1.12f);
        return b;
    }

    static class VolumeBar extends View {
        private float frac = 0.5f;
        private final Paint paint = new Paint(Paint.ANTI_ALIAS_FLAG);
        VolumeBar(Context c) { super(c); }
        void refresh(AudioManager am) {
            try {
                int max = am.getStreamMaxVolume(AudioManager.STREAM_MUSIC);
                int cur = am.getStreamVolume(AudioManager.STREAM_MUSIC);
                frac = max > 0 ? (float) cur / (float) max : 0f;
            } catch (Throwable ignored) {}
            invalidate();
        }
        @Override protected void onDraw(Canvas c) {
            float w = getWidth(), h = getHeight();
            if (w <= 0) return;
            int segs = 15;
            float gap = Fx.dp(this, 4f);
            float sw = (w - gap * (segs - 1)) / segs;
            int on = Math.round(frac * segs);
            for (int i = 0; i < segs; i++) {
                paint.setColor(i < on ? 0xFFFFFFFF : 0x40FFFFFF);
                c.drawRoundRect(new RectF(i * (sw + gap), h * 0.22f,
                        i * (sw + gap) + sw, h * 0.78f), sw / 2, sw / 2, paint);
            }
        }
    }

    // ---- apps ----
    private View sectionApps() {
        LinearLayout col = sectionRoot();
        col.addView(heading("Aplicativos"));
        int count = activity != null ? activity.getLaunchableApps().size() : 0;
        TextView info = text(count + " aplicativos na tela inicial", Fx.TEXT_SECONDARY, 0.016f, false);
        LinearLayout.LayoutParams ilp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        ilp.bottomMargin = Math.round(Fx.dp(getContext(), 18f));
        info.setLayoutParams(ilp);
        col.addView(info);

        FrameLayout row1 = listRow();
        LinearLayout i1 = rowInner(row1);
        rowIcon(i1, IconView.GRID, 24f);
        rowLabel(i1, "Ver todos os aplicativos", Fx.WHITE, 0.018f, true);
        spacerFlex(i1);
        addChevron(i1);
        row1.setOnClickListener(new View.OnClickListener() {
            @Override public void onClick(View v) {
                if (activity != null) activity.showScreen(MainActivity.SCREEN_APPS);
            }
        });
        col.addView(row1);

        FrameLayout row2 = listRow();
        LinearLayout i2 = rowInner(row2);
        rowIcon(i2, IconView.GEAR, 24f);
        rowLabel(i2, "Gerenciar aplicativos instalados", Fx.WHITE, 0.018f, true);
        spacerFlex(i2);
        addChevron(i2);
        row2.setOnClickListener(new View.OnClickListener() {
            @Override public void onClick(View v) {
                Intent intent = new Intent(Settings.ACTION_MANAGE_ALL_APPLICATIONS_SETTINGS);
                if (!openSystem(intent)) {
                    openSystem(new Intent(Settings.ACTION_APPLICATION_SETTINGS));
                }
            }
        });
        col.addView(row2);
        return col;
    }

    private void addChevron(LinearLayout inner) {
        IconView iv = new IconView(getContext(), IconView.CHEVRON_R);
        iv.setIconColor(Fx.TEXT_TERTIARY);
        int px = Math.round(Fx.dp(getContext(), 20f));
        iv.setLayoutParams(new LinearLayout.LayoutParams(px, px));
        inner.addView(iv);
    }

    // ---- profiles ----
    private View sectionProfiles() {
        LinearLayout col = sectionRoot();
        col.addView(heading("Perfis"));
        final HomeScreen.AvatarView bigAvatar = new HomeScreen.AvatarView(getContext());
        bigAvatar.setColors(Store.profileColor(getContext()));
        bigAvatar.setLetter(firstLetter());
        int asz = Math.round(Fx.dp(getContext(), 72f));

        FrameLayout card = listRow();
        LinearLayout inner = rowInner(card);
        bigAvatar.setLayoutParams(new LinearLayout.LayoutParams(asz, asz));
        inner.addView(bigAvatar);
        LinearLayout texts = new LinearLayout(getContext());
        texts.setOrientation(LinearLayout.VERTICAL);
        LinearLayout.LayoutParams tlp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        tlp.leftMargin = Math.round(Fx.dp(getContext(), 16f));
        texts.setLayoutParams(tlp);
        TextView nm = text(Store.profileName(getContext()), Fx.WHITE, 0.020f, true);
        texts.addView(nm);
        TextView sub = text("Perfil principal", Fx.TEXT_SECONDARY, 0.015f, false);
        texts.addView(sub);
        inner.addView(texts);
        col.addView(card);

        TextView hint = text("Cor do avatar", Fx.TEXT_SECONDARY, 0.015f, false);
        LinearLayout.LayoutParams hlp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        hlp.topMargin = Math.round(Fx.dp(getContext(), 14f));
        hlp.bottomMargin = Math.round(Fx.dp(getContext(), 14f));
        hint.setLayoutParams(hlp);
        col.addView(hint);

        final LinearLayout dots = new LinearLayout(getContext());
        dots.setOrientation(LinearLayout.HORIZONTAL);
        int cur = Store.profileColor(getContext());
        for (int i = 0; i < Store.AVATAR_COLORS.length; i++) {
            final int idx = i;
            FrameLayout dotBtn = new FrameLayout(getContext());
            int dsz = Math.round(Fx.dp(getContext(), 44f));
            LinearLayout.LayoutParams dlp = new LinearLayout.LayoutParams(dsz, dsz);
            if (i > 0) dlp.leftMargin = Math.round(Fx.dp(getContext(), 14f));
            dotBtn.setLayoutParams(dlp);
            dotBtn.setFocusable(true);
            ColorDot dot = new ColorDot(getContext(), Store.AVATAR_COLORS[i][0], Store.AVATAR_COLORS[i][1]);
            dotBtn.addView(dot, new FrameLayout.LayoutParams(
                    ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));
            if (Build.VERSION.SDK_INT >= 23) dotBtn.setForeground(colorRing(idx == cur));
            Fx.focusFx(dotBtn, 1.18f);
            dotBtn.setOnClickListener(new View.OnClickListener() {
                @Override public void onClick(View v) {
                    Store.setProfileColor(getContext(), idx);
                    bigAvatar.setColors(idx);
                    if (activity != null) {
                        activity.refreshProfiles();
                        activity.toast("Cor do avatar atualizada");
                    }
                    // refresh rings
                    if (Build.VERSION.SDK_INT >= 23) {
                        for (int j = 0; j < dots.getChildCount(); j++) {
                            dots.getChildAt(j).setForeground(colorRing(j == idx));
                        }
                    }
                }
            });
            dots.addView(dotBtn);
        }
        col.addView(dots);
        return col;
    }

    private String firstLetter() {
        String n = Store.profileName(getContext());
        return (n != null && n.length() > 0) ? String.valueOf(n.charAt(0)).toUpperCase() : "M";
    }

    private android.graphics.drawable.Drawable colorRing(boolean active) {
        GradientDrawable g = new GradientDrawable();
        g.setShape(GradientDrawable.OVAL);
        if (active) {
            g.setStroke(Math.max(2, Math.round(Fx.dp(getContext(), 3f))), 0xFFFFFFFF);
        } else {
            g.setStroke(Math.max(1, Math.round(Fx.dp(getContext(), 1f))), 0x33FFFFFF);
        }
        return g;
    }

    static class ColorDot extends View {
        private final int c1, c2;
        private final Paint paint = new Paint(Paint.ANTI_ALIAS_FLAG);
        ColorDot(Context c, int c1, int c2) { super(c); this.c1 = c1; this.c2 = c2; }
        @Override protected void onDraw(Canvas canvas) {
            float w = getWidth(), h = getHeight();
            if (w <= 0) return;
            paint.setShader(new android.graphics.LinearGradient(0, 0, w, h, c1, c2,
                    android.graphics.Shader.TileMode.CLAMP));
            canvas.drawCircle(w / 2f, h / 2f, Math.min(w, h) / 2f, paint);
        }
    }

    // ---- screensaver ----
    private View sectionScreensaver() {
        LinearLayout col = sectionRoot();
        col.addView(heading("Tela de descanso"));
        FrameLayout row = listRow();
        LinearLayout inner = rowInner(row);
        rowIcon(inner, IconView.MOON, 24f);
        rowLabel(inner, "Ativar descansador de tela", Fx.WHITE, 0.018f, true);
        spacerFlex(inner);
        final GlassSwitch sw = new GlassSwitch(getContext());
        sw.setOn(Store.screensaver(getContext()));
        int sws = Math.round(Fx.dp(getContext(), 54f));
        sw.setLayoutParams(new LinearLayout.LayoutParams(sws, asz2()));
        inner.addView(sw);
        row.setOnClickListener(new View.OnClickListener() {
            @Override public void onClick(View v) {
                boolean nv = !Store.screensaver(getContext());
                Store.setScreensaver(getContext(), nv);
                sw.setOn(nv);
                if (activity != null) {
                    activity.toast(nv ? "Descansador de tela ativado" : "Descansador de tela desativado");
                }
            }
        });
        col.addView(row);
        TextView hint = text("Exibe imagens quando a TV ficar ociosa por alguns minutos.",
                Fx.TEXT_SECONDARY, 0.0145f, false);
        col.addView(hint);
        return col;
    }

    private int asz2() { return Math.round(Fx.dp(getContext(), 30f)); }

    static class GlassSwitch extends View {
        private boolean on = true;
        private float animT = 1f;
        private final Paint paint = new Paint(Paint.ANTI_ALIAS_FLAG);
        GlassSwitch(Context c) { super(c); }
        void setOn(boolean v) {
            on = v;
            // animate knob
            final float from = animT;
            final float to = v ? 1f : 0f;
            android.animation.ValueAnimator a =
                    android.animation.ValueAnimator.ofFloat(from, to);
            a.setDuration(220);
            a.setInterpolator(Fx.SPRING_SNAPPY);
            a.addUpdateListener(new android.animation.ValueAnimator.AnimatorUpdateListener() {
                @Override public void onAnimationUpdate(android.animation.ValueAnimator an) {
                    animT = ((Float) an.getAnimatedValue()).floatValue();
                    invalidate();
                }
            });
            a.start();
        }
        @Override protected void onDraw(Canvas c) {
            float w = getWidth(), h = getHeight();
            if (w <= 0) return;
            float r = h / 2f;
            int track = blend(0xFF30D158, 0xFF48484A, animT);
            paint.setColor(track);
            c.drawRoundRect(new RectF(0, 0, w, h), r, r, paint);
            float kr = r - Fx.dp(this, 3f);
            float kx = r + (w - 2 * r) * animT;
            paint.setColor(0xFFF2F2F7);
            c.drawCircle(kx, h / 2f, kr, paint);
        }
        private int blend(int c1, int c2, float t) {
            int r = (int) (((c1 >> 16) & 0xFF) * t + ((c2 >> 16) & 0xFF) * (1 - t));
            int g = (int) (((c1 >> 8) & 0xFF) * t + ((c2 >> 8) & 0xFF) * (1 - t));
            int b = (int) ((c1 & 0xFF) * t + (c2 & 0xFF) * (1 - t));
            return 0xFF000000 | (r << 16) | (g << 8) | b;
        }
    }

    // ---- about ----
    private View sectionAbout() {
        LinearLayout col = sectionRoot();
        col.addView(heading("Sobre"));
        addInfoRow(col, "Aplicativo", "Liquid TV Launcher");
        addInfoRow(col, "Versão", "1.0");
        addInfoRow(col, "Modelo do aparelho", Build.MODEL != null ? Build.MODEL : "TV Box");
        addInfoRow(col, "Android", (Build.VERSION.RELEASE != null ? Build.VERSION.RELEASE : "?")
                + " (API " + Build.VERSION.SDK_INT + ")");
        String ip = ipAddress();
        addInfoRow(col, "Endereço IP", ip != null ? ip : "—");
        addInfoRow(col, "Pacote", "br.com.miguel.liquidtv");
        return col;
    }

    private void addInfoRow(LinearLayout col, String label, String value) {
        FrameLayout row = listRow();
        row.setFocusable(false);
        LinearLayout inner = rowInner(row);
        rowLabel(inner, label, Fx.TEXT_SECONDARY, 0.016f, false);
        spacerFlex(inner);
        rightText(inner, value, Fx.WHITE, 0.016f);
        col.addView(row);
    }

    // ---------------- system helpers ----------------
    private boolean openSystem(Intent intent) {
        try {
            intent.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
            getContext().startActivity(intent);
            return true;
        } catch (Throwable t) {
            if (activity != null) activity.toast("Não foi possível abrir as configurações");
            return false;
        }
    }

    @SuppressWarnings("deprecation")
    private boolean isWifiEnabled() {
        try {
            WifiManager wm = (WifiManager) getContext().getApplicationContext()
                    .getSystemService(Context.WIFI_SERVICE);
            return wm != null && wm.isWifiEnabled();
        } catch (Throwable t) { return false; }
    }

    @SuppressWarnings("deprecation")
    private String wifiSsid() {
        try {
            WifiManager wm = (WifiManager) getContext().getApplicationContext()
                    .getSystemService(Context.WIFI_SERVICE);
            if (wm == null) return null;
            WifiInfo wi = wm.getConnectionInfo();
            if (wi == null) return null;
            String s = wi.getSSID();
            if (s != null) {
                s = s.replace("\"", "").trim();
                if (s.length() > 0 && !"<unknown ssid>".equals(s)) return s;
            }
        } catch (Throwable ignored) {}
        return "Minha rede";
    }

    @SuppressWarnings("deprecation")
    private String signalText() {
        try {
            WifiManager wm = (WifiManager) getContext().getApplicationContext()
                    .getSystemService(Context.WIFI_SERVICE);
            if (wm == null) return "—";
            WifiInfo wi = wm.getConnectionInfo();
            if (wi == null) return "—";
            int rssi = wi.getRssi();
            if (rssi >= -55) return "Excelente";
            if (rssi >= -67) return "Boa";
            if (rssi >= -78) return "Razoável";
            return "Fraca";
        } catch (Throwable t) { return "—"; }
    }

    private String ipAddress() {
        try {
            WifiManager wm = (WifiManager) getContext().getApplicationContext()
                    .getSystemService(Context.WIFI_SERVICE);
            if (wm != null) {
                @SuppressWarnings("deprecation")
                int ip = wm.getConnectionInfo().getIpAddress();
                if (ip != 0) {
                    return (ip & 0xFF) + "." + ((ip >> 8) & 0xFF) + "."
                            + ((ip >> 16) & 0xFF) + "." + ((ip >> 24) & 0xFF);
                }
            }
        } catch (Throwable ignored) {}
        try {
            List<NetworkInterface> ifs = Collections.list(NetworkInterface.getNetworkInterfaces());
            for (NetworkInterface ni : ifs) {
                if (!ni.isUp() || ni.isLoopback()) continue;
                List<InetAddress> addrs = Collections.list(ni.getInetAddresses());
                for (InetAddress a : addrs) {
                    if (!a.isLoopbackAddress()) {
                        String s = a.getHostAddress();
                        if (s != null && s.contains(".")) return s;
                    }
                }
            }
        } catch (Throwable ignored) {}
        return "192.168.0.10";
    }

    @Override public void onShow() {
        selectSection(selected >= 0 ? selected : 0, false);
        if (menuItems[0] != null) {
            final View first = menuItems[selected >= 0 ? selected : 0];
            first.post(new Runnable() {
                @Override public void run() { first.requestFocus(); }
            });
        }
    }
}
