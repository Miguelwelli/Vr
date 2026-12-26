package br.com.miguel.liquidtv;

import android.content.Context;
import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.LinearGradient;
import android.graphics.Paint;
import android.graphics.Path;
import android.graphics.Rect;
import android.graphics.RectF;
import android.graphics.Shader;
import android.graphics.Typeface;
import android.graphics.drawable.Drawable;
import android.view.Gravity;
import android.view.View;
import android.view.ViewGroup;
import android.widget.FrameLayout;
import android.widget.ImageView;
import android.widget.LinearLayout;
import android.widget.TextView;

import java.util.ArrayList;
import java.util.List;

/** Home: greeting, continue-watching row, now-playing mini glass card, dock. */
public class HomeScreen extends BaseScreen {

    // brands
    static final int B_YOUTUBE = 1, B_NETFLIX = 2, B_PRIME = 3, B_GLOBO = 4, B_SPOTIFY = 5, B_PLAY = 6;
    static final String PKG_YOUTUBE = "com.google.android.youtube";
    static final String PKG_NETFLIX = "com.netflix.mediaclient";
    static final String PKG_PRIME = "com.amazon.amazonvideo.livingroom";
    static final String PKG_PRIME2 = "com.amazon.avod";
    static final String PKG_GLOBO = "com.globo.globoplay";
    static final String PKG_SPOTIFY = "com.spotify.music";
    static final String PKG_PLAY = "com.android.vending";

    private TextView nameText;
    private AvatarView avatar;
    private TextView npTitle, npArtist, npPos, npDur;
    private MiniSeek npSeek;
    private IconView npPlayIcon;
    private MiniEq npEq;
    private TextView dockLabel;
    private final List<View> entrance = new ArrayList<View>();
    private ContinueCard firstCard;

    public HomeScreen(Context ctx) {
        super(ctx);
        buildProfilePill();
        buildStatusPill();
        buildHeader();
        buildNowPlaying();
        buildContinueRow();
        // dock built in bindActivity(), when the Activity (and app icons) exist
    }
    private boolean dockBuilt = false;

    // ---------------- profile pill ----------------
    private void buildProfilePill() {
        FrameLayout pill = new FrameLayout(getContext());
        pill.setBackground(Fx.glassFor(pill, 999f));
        Fx.softShadow(pill, 999f);
        LinearLayout row = new LinearLayout(getContext());
        row.setOrientation(LinearLayout.HORIZONTAL);
        row.setGravity(Gravity.CENTER_VERTICAL);
        int pad = Math.round(Fx.dp(getContext(), 7f));
        row.setPadding(pad, pad, Math.round(Fx.dp(getContext(), 16f)), pad);
        avatar = new AvatarView(getContext());
        int av = Math.round(Fx.dp(getContext(), 44f));
        avatar.setLayoutParams(new LinearLayout.LayoutParams(av, av));
        row.addView(avatar);
        nameText = text("Olá, Miguel", Fx.WHITE, 0.0175f, true);
        LinearLayout.LayoutParams nlp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        nlp.leftMargin = Math.round(Fx.dp(getContext(), 12f));
        nameText.setLayoutParams(nlp);
        row.addView(nameText);
        pill.addView(row);
        addAt(pill, 0.043f, 0.045f, 0.158f, 0.080f);
        entrance.add(pill);
        refreshProfile();
    }

    public void refreshProfile() {
        String name = Store.profileName(getContext());
        if (nameText != null) nameText.setText("Olá, " + name);
        if (avatar != null) avatar.setLetter(name != null && name.length() > 0
                ? String.valueOf(name.charAt(0)).toUpperCase() : "M");
        if (avatar != null) avatar.setColors(Store.profileColor(getContext()));
    }

    // ---------------- status pill ----------------
    private void buildStatusPill() {
        FrameLayout pill = new FrameLayout(getContext());
        pill.setBackground(Fx.glassFor(pill, 999f));
        Fx.softShadow(pill, 999f);
        LinearLayout row = new LinearLayout(getContext());
        row.setOrientation(LinearLayout.HORIZONTAL);
        row.setGravity(Gravity.CENTER);
        row.setPadding(Math.round(Fx.dp(getContext(), 18f)), 0,
                Math.round(Fx.dp(getContext(), 18f)), 0);
        IconView sun = new IconView(getContext(), IconView.SUN);
        int ip = Math.round(Fx.dp(getContext(), 26f));
        sun.setLayoutParams(new LinearLayout.LayoutParams(ip, ip));
        row.addView(sun);
        TextView temp = text("27°", Fx.WHITE, 0.0175f, true);
        LinearLayout.LayoutParams tlp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        tlp.leftMargin = Math.round(Fx.dp(getContext(), 8f));
        temp.setLayoutParams(tlp);
        row.addView(temp);
        View div = new View(getContext());
        div.setBackgroundColor(0x40FFFFFF);
        LinearLayout.LayoutParams dlp = new LinearLayout.LayoutParams(
                Math.max(1, Math.round(Fx.dp(getContext(), 1f))),
                Math.round(Fx.dp(getContext(), 22f)));
        dlp.leftMargin = Math.round(Fx.dp(getContext(), 14f));
        dlp.rightMargin = Math.round(Fx.dp(getContext(), 14f));
        div.setLayoutParams(dlp);
        row.addView(div);
        IconView wifi = new IconView(getContext(), IconView.WIFI);
        wifi.setLayoutParams(new LinearLayout.LayoutParams(ip, ip));
        row.addView(wifi);
        TextView clock = text("12:32", Fx.WHITE, 0.0175f, true);
        LinearLayout.LayoutParams clp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        clp.leftMargin = Math.round(Fx.dp(getContext(), 10f));
        clock.setLayoutParams(clp);
        row.addView(clock);
        pill.addView(row);
        addAt(pill, 0.762f, 0.045f, 0.195f, 0.080f);
        entrance.add(pill);
        if (activity != null) activity.registerClock(clock);
        pendingClock = clock;
    }
    private TextView pendingClock;

    // ---------------- header ----------------
    private void buildHeader() {
        TextView date = text("", Fx.TEXT_SECONDARY, 0.0205f, false);
        date.setTypeface(Typeface.create("sans-serif-medium", Typeface.NORMAL));
        addAt(date, 0.062f, 0.196f, 0.5f, 0.045f);
        entrance.add(date);
        pendingDate = date;

        TextView title = text("O que vamos assistir?", Fx.WHITE, 0.0495f, true);
        title.setTypeface(Typeface.create("sans-serif-medium", Typeface.BOLD));
        addAt(title, 0.058f, 0.230f, 0.66f, 0.115f);
        entrance.add(title);

        TextView section = text("Continuar assistindo", Fx.WHITE, 0.0215f, true);
        section.setTypeface(Typeface.create("sans-serif-medium", Typeface.BOLD));
        addAt(section, 0.062f, 0.468f, 0.4f, 0.050f);
        entrance.add(section);
    }
    private TextView pendingDate;

    public void bindActivity(MainActivity a) {
        if (pendingClock != null) a.registerClock(pendingClock);
        if (pendingDate != null) a.registerDate(pendingDate);
        if (!dockBuilt) {
            dockBuilt = true;
            buildDock();
        }
    }

    // ---------------- now playing mini card ----------------
    private void buildNowPlaying() {
        final FrameLayout card = new FrameLayout(getContext());
        card.setBackground(Fx.glassFor(card, 20f));
        Fx.softShadow(card, 20f);
        card.setClickable(true);
        card.setOnClickListener(new View.OnClickListener() {
            @Override public void onClick(View v) {
                if (activity != null) activity.showScreen(MainActivity.SCREEN_MUSIC);
            }
        });

        LinearLayout col = new LinearLayout(getContext());
        col.setOrientation(LinearLayout.VERTICAL);
        int p = Math.round(Fx.dp(getContext(), 16f));
        col.setPadding(p, p, p, Math.round(Fx.dp(getContext(), 12f)));

        // top row: thumb + texts + eq
        LinearLayout topRow = new LinearLayout(getContext());
        topRow.setOrientation(LinearLayout.HORIZONTAL);
        ImageView thumb = new ImageView(getContext());
        Bitmap albumBmp = Fx.assetBitmapFit(getContext(), "album.jpg", 240, 240);
        thumb.setImageBitmap(albumBmp);
        thumb.setScaleType(ImageView.ScaleType.CENTER_CROP);
        int tp = Math.round(Fx.dp(getContext(), 54f));
        LinearLayout.LayoutParams tlp = new LinearLayout.LayoutParams(tp, tp);
        thumb.setLayoutParams(tlp);
        Fx.softShadow(thumb, 10f);
        thumb.setOutlineProvider(new android.view.ViewOutlineProvider() {
            @Override public void getOutline(View v, android.graphics.Outline o) {
                o.setRoundRect(0, 0, v.getWidth(), v.getHeight(), Fx.dp(v, 10f));
            }
        });
        thumb.setClipToOutline(true);
        topRow.addView(thumb);

        LinearLayout texts = new LinearLayout(getContext());
        texts.setOrientation(LinearLayout.VERTICAL);
        LinearLayout.LayoutParams txtlp = new LinearLayout.LayoutParams(0,
                ViewGroup.LayoutParams.WRAP_CONTENT, 1f);
        txtlp.leftMargin = Math.round(Fx.dp(getContext(), 12f));
        texts.setLayoutParams(txtlp);
        TextView nowLabel = text("Tocando agora", Fx.TEXT_TERTIARY, 0.0085f, false);
        texts.addView(nowLabel);
        npTitle = text("Música de exemplo", Fx.WHITE, 0.0115f, true);
        texts.addView(npTitle);
        npArtist = text("Artista", Fx.TEXT_SECONDARY, 0.0105f, false);
        texts.addView(npArtist);
        topRow.addView(texts);

        npEq = new MiniEq(getContext());
        int eqp = Math.round(Fx.dp(getContext(), 22f));
        npEq.setLayoutParams(new LinearLayout.LayoutParams(eqp, eqp));
        topRow.addView(npEq);
        col.addView(topRow);

        // seek
        npSeek = new MiniSeek(getContext());
        LinearLayout.LayoutParams sklp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, Math.round(Fx.dp(getContext(), 18f)));
        sklp.topMargin = Math.round(Fx.dp(getContext(), 10f));
        npSeek.setLayoutParams(sklp);
        col.addView(npSeek);

        // times row
        LinearLayout times = new LinearLayout(getContext());
        times.setOrientation(LinearLayout.HORIZONTAL);
        npPos = text("1:12", Fx.TEXT_SECONDARY, 0.0078f, false);
        times.addView(npPos);
        View spacer = new View(getContext());
        spacer.setLayoutParams(new LinearLayout.LayoutParams(0, 1, 1f));
        times.addView(spacer);
        npDur = text("3:24", Fx.TEXT_SECONDARY, 0.0078f, false);
        times.addView(npDur);
        col.addView(times);

        // controls row
        LinearLayout controls = new LinearLayout(getContext());
        controls.setOrientation(LinearLayout.HORIZONTAL);
        controls.setGravity(Gravity.RIGHT);
        LinearLayout.LayoutParams clp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        clp.topMargin = Math.round(Fx.dp(getContext(), 4f));
        controls.setLayoutParams(clp);

        FrameLayout prevBtn = roundButton(IconView.PREV, 32f, 17f, Fx.WHITE);
        prevBtn.setOnClickListener(new View.OnClickListener() {
            @Override public void onClick(View v) { Player.get().prev(); }
        });
        controls.addView(prevBtn);

        // play button (white)
        FrameLayout playBtn = new FrameLayout(getContext());
        int pplay = Math.round(Fx.dp(getContext(), 44f));
        LinearLayout.LayoutParams plp = new LinearLayout.LayoutParams(pplay, pplay);
        plp.leftMargin = Math.round(Fx.dp(getContext(), 10f));
        plp.rightMargin = Math.round(Fx.dp(getContext(), 10f));
        playBtn.setLayoutParams(plp);
        playBtn.setBackground(Fx.gradientRound(0xFFFFFFFF, 0xFFE8E8EE, 999f, getContext()));
        playBtn.setFocusable(true);
        npPlayIcon = new IconView(getContext(), IconView.PAUSE);
        npPlayIcon.setIconColor(Fx.DARK);
        int pip = Math.round(Fx.dp(getContext(), 20f));
        FrameLayout.LayoutParams piplp = new FrameLayout.LayoutParams(pip, pip);
        piplp.gravity = Gravity.CENTER;
        npPlayIcon.setLayoutParams(piplp);
        playBtn.addView(npPlayIcon);
        Fx.focusFx(playBtn, 1.12f);
        playBtn.setOnClickListener(new View.OnClickListener() {
            @Override public void onClick(View v) { Player.get().toggle(); }
        });
        controls.addView(playBtn);

        FrameLayout nextBtn = roundButton(IconView.NEXT, 32f, 17f, Fx.WHITE);
        nextBtn.setOnClickListener(new View.OnClickListener() {
            @Override public void onClick(View v) { Player.get().next(); }
        });
        controls.addView(nextBtn);

        FrameLayout expandBtn = roundButton(IconView.EXPAND, 32f, 16f, Fx.WHITE);
        LinearLayout.LayoutParams elp = new LinearLayout.LayoutParams(
                Math.round(Fx.dp(getContext(), 32f)), Math.round(Fx.dp(getContext(), 32f)));
        elp.leftMargin = Math.round(Fx.dp(getContext(), 12f));
        expandBtn.setLayoutParams(elp);
        expandBtn.setOnClickListener(new View.OnClickListener() {
            @Override public void onClick(View v) {
                if (activity != null) activity.showScreen(MainActivity.SCREEN_MUSIC);
            }
        });
        controls.addView(expandBtn);
        col.addView(controls);

        card.addView(col);
        addAt(card, 0.717f, 0.248f, 0.228f, 0.202f);
        entrance.add(card);

        Player.get().addListener(new Player.Listener() {
            @Override public void onStateChanged() { syncNowPlaying(); }
        });
        syncNowPlaying();
    }

    private void syncNowPlaying() {
        Player pl = Player.get();
        if (npTitle != null) npTitle.setText(pl.title);
        if (npArtist != null) npArtist.setText(pl.artist);
        if (npPos != null) npPos.setText(Fx.formatTime(pl.positionMs));
        if (npDur != null) npDur.setText(Fx.formatTime(pl.durationMs));
        if (npSeek != null) npSeek.setFraction(pl.durationMs > 0
                ? (float) pl.positionMs / (float) pl.durationMs : 0f);
        if (npPlayIcon != null) npPlayIcon.setType(pl.playing ? IconView.PAUSE : IconView.PLAY);
        if (npEq != null) npEq.setPlaying(pl.playing);
    }

    // ---------------- continue watching ----------------
    private void buildContinueRow() {
        LinearLayout row = new LinearLayout(getContext());
        row.setOrientation(LinearLayout.HORIZONTAL);
        Object[][] data = new Object[][]{
                {"card_hiker.jpg", B_YOUTUBE, PKG_YOUTUBE, 0.62f, 0xFFFF0033},
                {"card_forest.jpg", B_NETFLIX, PKG_NETFLIX, 0.45f, 0xFFE50914},
                {"card_city.jpg", B_PRIME, PKG_PRIME, 0.18f, 0xFF00A8E1},
                {"card_waterfall.jpg", B_GLOBO, PKG_GLOBO, 0.35f, 0xFFFF5A2A},
        };
        int gap = Math.round(Fx.dp(getContext(), 18f));
        for (int i = 0; i < data.length; i++) {
            final String pkg = (String) data[i][2];
            final int brand = (Integer) data[i][1];
            ContinueCard card = new ContinueCard(getContext(),
                    (String) data[i][0], brand, (Float) data[i][3], (Integer) data[i][4]);
            LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(0,
                    ViewGroup.LayoutParams.MATCH_PARENT, 1f);
            if (i > 0) lp.leftMargin = gap;
            card.setLayoutParams(lp);
            card.setFocusable(true);
            Fx.focusFx(card, 1.045f);
            card.setOnClickListener(new View.OnClickListener() {
                @Override public void onClick(View v) {
                    if (activity == null) return;
                    String use = pkg;
                    if (brand == B_PRIME && !activity.hasPackage(PKG_PRIME) && activity.hasPackage(PKG_PRIME2)) {
                        use = PKG_PRIME2;
                    }
                    if (!activity.launchPackage(use)) {
                        activity.toast("App não instalado neste aparelho");
                    }
                }
            });
            row.addView(card);
            entrance.add(card);
            if (firstCard == null) firstCard = card;
        }
        addAt(row, 0.052f, 0.532f, 0.896f, 0.250f);
    }

    // ---------------- dock ----------------
    private void buildDock() {
        // floating label above dock
        dockLabel = text("", Fx.WHITE, 0.014f, true);
        dockLabel.setGravity(Gravity.CENTER);
        dockLabel.setAlpha(0f);
        addAt(dockLabel, 0.40f, 0.745f, 0.20f, 0.040f);

        LinearLayout dock = new LinearLayout(getContext());
        dock.setOrientation(LinearLayout.HORIZONTAL);
        dock.setGravity(Gravity.CENTER);
        dock.setBackground(Fx.glassFor(dock, 34f));
        Fx.softShadow(dock, 34f);
        int dp8 = Math.round(Fx.dp(getContext(), 14f));
        dock.setPadding(dp8, dp8, dp8, dp8);

        Object[][] apps = new Object[][]{
                {PKG_YOUTUBE, B_YOUTUBE, "YouTube"},
                {PKG_NETFLIX, B_NETFLIX, "Netflix"},
                {PKG_SPOTIFY, B_SPOTIFY, "Spotify"},
                {PKG_PLAY, B_PLAY, "Play Store"},
        };
        List<View> tiles = new ArrayList<View>();
        for (int i = 0; i < apps.length; i++) {
            final String pkg = (String) apps[i][0];
            final int brand = (Integer) apps[i][1];
            final String label = (String) apps[i][2];
            FrameLayout tile = makeDockTile();
            Drawable icon = (activity != null) ? activity.getAppIcon(pkg) : null;
            if (icon != null) {
                ImageView iv = new ImageView(getContext());
                iv.setImageDrawable(icon);
                int ipad = Math.round(Fx.dp(getContext(), 9f));
                iv.setPadding(ipad, ipad, ipad, ipad);
                tile.addView(iv);
            } else {
                tile.addView(new BrandIcon(getContext(), brand));
            }
            tile.setOnClickListener(new View.OnClickListener() {
                @Override public void onClick(View v) {
                    if (activity != null && !activity.launchPackage(pkg)) {
                        activity.toast(label + " não instalado");
                    }
                }
            });
            attachDockFocus(tile, label);
            LinearLayout.LayoutParams lp = tileLp(tiles.size());
            tile.setLayoutParams(lp);
            dock.addView(tile);
            tiles.add(tile);
        }

        // settings tile
        FrameLayout gearTile = makeDockTile();
        gearTile.setBackground(Fx.solidRound(0x59FFFFFF, 22f, getContext()));
        IconView gear = new IconView(getContext(), IconView.GEAR);
        gear.setIconColor(Fx.WHITE);
        FrameLayout.LayoutParams glp = new FrameLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT);
        int gpad = Math.round(Fx.dp(getContext(), 13f));
        gear.setPadding(gpad, gpad, gpad, gpad);
        gear.setLayoutParams(glp);
        gearTile.addView(gear);
        gearTile.setOnClickListener(new View.OnClickListener() {
            @Override public void onClick(View v) {
                if (activity != null) activity.showScreen(MainActivity.SCREEN_SETTINGS);
            }
        });
        attachDockFocus(gearTile, "Configurações");
        gearTile.setLayoutParams(tileLp(tiles.size()));
        dock.addView(gearTile);
        tiles.add(gearTile);

        // apps grid tile
        FrameLayout gridTile = makeDockTile();
        gridTile.setBackground(Fx.solidRound(0x59FFFFFF, 22f, getContext()));
        IconView grid = new IconView(getContext(), IconView.GRID);
        grid.setIconColor(Fx.WHITE);
        grid.setPadding(gpad, gpad, gpad, gpad);
        grid.setLayoutParams(glp);
        gridTile.addView(grid);
        gridTile.setOnClickListener(new View.OnClickListener() {
            @Override public void onClick(View v) {
                if (activity != null) activity.showScreen(MainActivity.SCREEN_APPS);
            }
        });
        attachDockFocus(gridTile, "Aplicativos");
        gridTile.setLayoutParams(tileLp(tiles.size()));
        dock.addView(gridTile);
        tiles.add(gridTile);

        addAt(dock, 0.205f, 0.795f, 0.590f, 0.155f);
        entrance.add(dock);
    }

    private LinearLayout.LayoutParams tileLp(int index) {
        int sz = Math.round(Fx.dp(getContext(), 66f));
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(sz, sz);
        if (index > 0) lp.leftMargin = Math.round(Fx.dp(getContext(), 14f));
        return lp;
    }

    private FrameLayout makeDockTile() {
        FrameLayout tile = new FrameLayout(getContext());
        tile.setFocusable(true);
        tile.setBackground(Fx.glassFor(tile, 999f));
        Fx.softShadow(tile, 999f);
        return tile;
    }

    private void attachDockFocus(final View tile, final String label) {
        tile.setOnFocusChangeListener(new View.OnFocusChangeListener() {
            @Override public void onFocusChange(View v, boolean focused) {
                Fx.springScale(v, focused ? 1.18f : 1.0f);
                v.setElevation(Fx.dp(v, focused ? 26f : 10f));
                android.graphics.drawable.Drawable bg = v.getBackground();
                if (bg instanceof Fx.GlassDrawable) ((Fx.GlassDrawable) bg).setFocused(focused);
                if (focused) showDockLabel(label);
                else hideDockLabel();
            }
        });
    }

    private void showDockLabel(String label) {
        if (dockLabel == null) return;
        dockLabel.setText(label);
        dockLabel.animate().cancel();
        dockLabel.setTranslationY(Fx.dp(dockLabel, 10f));
        dockLabel.animate().alpha(1f).translationY(0f).setDuration(260)
                .setInterpolator(Fx.SPRING_SNAPPY).start();
    }

    private void hideDockLabel() {
        if (dockLabel == null) return;
        dockLabel.animate().alpha(0f).setDuration(160).start();
    }

    @Override public void onShow() {
        refreshProfile();
        syncNowPlaying();
        View[] arr = entrance.toArray(new View[entrance.size()]);
        Fx.staggerIn(arr, 55);
        if (firstCard != null) {
            firstCard.post(new Runnable() {
                @Override public void run() { firstCard.requestFocus(); }
            });
        }
    }

    // ================= inner views =================

    /** Circle avatar with gradient + initial. */
    static class AvatarView extends View {
        private String letter = "M";
        private int ci = 0;
        private final Paint paint = new Paint(Paint.ANTI_ALIAS_FLAG);
        public AvatarView(Context c) { super(c); }
        void setLetter(String l) { letter = l; invalidate(); }
        void setColors(int idx) { ci = idx; invalidate(); }
        @Override protected void onDraw(Canvas c) {
            int w = getWidth(), h = getHeight();
            if (w <= 0) return;
            int[][] cols = Store.AVATAR_COLORS;
            int[] pair = cols[Math.abs(ci) % cols.length];
            paint.setShader(new LinearGradient(0, 0, w, h, pair[0], pair[1], Shader.TileMode.CLAMP));
            c.drawCircle(w / 2f, h / 2f, Math.min(w, h) / 2f, paint);
            paint.setShader(null);
            paint.setColor(Color.WHITE);
            paint.setTypeface(Typeface.create("sans-serif-medium", Typeface.BOLD));
            paint.setTextSize(w * 0.46f);
            paint.setTextAlign(Paint.Align.CENTER);
            float ty = h / 2f - (paint.descent() + paint.ascent()) / 2f;
            c.drawText(letter, w / 2f, ty, paint);
        }
    }

    /** Tiny animated equalizer bars for the mini player. */
    static class MiniEq extends View {
        private boolean playing = true;
        private float phase = 0f;
        private android.animation.ValueAnimator anim;
        private final Paint paint = new Paint(Paint.ANTI_ALIAS_FLAG);
        public MiniEq(Context c) {
            super(c);
            paint.setColor(0xCCFFFFFF);
        }
        void setPlaying(boolean p) {
            playing = p;
            if (p && anim == null) {
                anim = android.animation.ValueAnimator.ofFloat(0f, 1f);
                anim.setDuration(900);
                anim.setRepeatCount(android.animation.ValueAnimator.INFINITE);
                anim.setInterpolator(new android.view.animation.LinearInterpolator());
                anim.addUpdateListener(new android.animation.ValueAnimator.AnimatorUpdateListener() {
                    @Override public void onAnimationUpdate(android.animation.ValueAnimator a) {
                        phase = ((Float) a.getAnimatedValue()).floatValue() * (float) (Math.PI * 2);
                        invalidate();
                    }
                });
                anim.start();
            } else if (!p && anim != null) {
                anim.cancel(); anim = null; invalidate();
            }
        }
        @Override protected void onDraw(Canvas c) {
            float w = getWidth(), h = getHeight();
            if (w <= 0) return;
            int bars = 4;
            float bw = w / (bars * 2f) * 1.1f;
            float gap = (w - bars * bw) / (bars - 1);
            for (int i = 0; i < bars; i++) {
                float t = playing ? (0.45f + 0.55f * Math.abs(
                        (float) Math.sin(phase + i * 1.7f))) : 0.45f;
                float bh = h * t;
                float x = i * (bw + gap);
                paint.setColor(playing ? 0xE6FFFFFF : 0x80FFFFFF);
                c.drawRoundRect(new RectF(x, h - bh, x + bw, h), bw / 2, bw / 2, paint);
            }
        }
    }

    /** Mini progress line for the now-playing card. */
    static class MiniSeek extends View {
        private float frac = 0f;
        private final Paint track = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Paint fillp = new Paint(Paint.ANTI_ALIAS_FLAG);
        public MiniSeek(Context c) { super(c); }
        void setFraction(float f) { frac = Math.max(0f, Math.min(1f, f)); invalidate(); }
        @Override protected void onDraw(Canvas c) {
            float w = getWidth(), h = getHeight();
            if (w <= 0) return;
            float th = Math.max(2f, Fx.dp(this, 4f));
            float cy = h / 2f;
            track.setColor(0x40FFFFFF);
            c.drawRoundRect(new RectF(0, cy - th / 2, w, cy + th / 2), th / 2, th / 2, track);
            fillp.setColor(0xFFFFFFFF);
            float fw = w * frac;
            if (fw > th) c.drawRoundRect(new RectF(0, cy - th / 2, fw, cy + th / 2), th / 2, th / 2, fillp);
            float kr = Math.max(4f, Fx.dp(this, 7f));
            c.drawCircle(fw, cy, kr, fillp);
        }
    }

    /** "Continuar assistindo" poster card. */
    static class ContinueCard extends View {
        private final Bitmap bmp;
        private final int brand;
        private final float progress;
        private final int progressColor;
        private final Paint paint = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Paint textPaint = new Paint(Paint.ANTI_ALIAS_FLAG);

        ContinueCard(Context c, String asset, int brand, float progress, int progressColor) {
            super(c);
            this.bmp = Fx.assetBitmap(c, asset);
            this.brand = brand;
            this.progress = progress;
            this.progressColor = progressColor;
        }

        @Override protected void onDraw(Canvas c) {
            float w = getWidth(), h = getHeight();
            if (w <= 0 || h <= 0) return;
            float pad = Fx.dp(this, isFocused() ? 5f : 7f);
            float radius = Fx.dp(this, 20f);
            RectF imgRect = new RectF(pad, pad, w - pad, h - pad);
            if (bmp != null) {
                c.save();
                Path clip = new Path();
                clip.addRoundRect(imgRect, radius, radius, Path.Direction.CW);
                c.clipPath(clip);
                // center crop
                float scale = Math.max(imgRect.width() / bmp.getWidth(),
                        imgRect.height() / bmp.getHeight());
                float sw = imgRect.width() / scale, sh = imgRect.height() / scale;
                float sx = (bmp.getWidth() - sw) / 2f, sy = (bmp.getHeight() - sh) / 2f;
                Rect src = new Rect(Math.round(sx), Math.round(sy),
                        Math.round(sx + sw), Math.round(sy + sh));
                c.drawBitmap(bmp, src, imgRect, paint);
                // bottom scrim
                float scrimTop = imgRect.top + imgRect.height() * 0.55f;
                paint.setShader(new LinearGradient(0, scrimTop, 0, imgRect.bottom,
                        0x00000000, 0xB3000000, Shader.TileMode.CLAMP));
                c.drawRect(imgRect, paint);
                paint.setShader(null);
                c.restore();
            } else {
                paint.setColor(0xFF223047);
                c.drawRoundRect(imgRect, radius, radius, paint);
            }

            drawBadge(c, imgRect);

            // progress bar
            float pbY = imgRect.bottom - Fx.dp(this, 14f);
            float pbX0 = imgRect.left + Fx.dp(this, 14f);
            float pbX1 = imgRect.right - Fx.dp(this, 14f);
            float pbH = Fx.dp(this, 5f);
            paint.setColor(0x59FFFFFF);
            c.drawRoundRect(new RectF(pbX0, pbY, pbX1, pbY + pbH), pbH / 2, pbH / 2, paint);
            paint.setColor(progressColor);
            float pw = (pbX1 - pbX0) * progress;
            if (pw > pbH) {
                c.drawRoundRect(new RectF(pbX0, pbY, pbX0 + pw, pbY + pbH), pbH / 2, pbH / 2, paint);
            }

            if (isFocused()) {
                paint.setStyle(Paint.Style.STROKE);
                paint.setStrokeWidth(Fx.dp(this, 3.5f));
                paint.setColor(0xFFFFFFFF);
                float inset = Fx.dp(this, 1.75f);
                c.drawRoundRect(new RectF(inset, inset, w - inset, h - inset),
                        radius + pad, radius + pad, paint);
                paint.setStyle(Paint.Style.FILL);
            }
        }

        private void drawBadge(Canvas c, RectF img) {
            float bx = img.left + Fx.dp(this, 12f);
            float by = img.bottom - Fx.dp(this, 42f);
            float bh = Fx.dp(this, 24f);
            String label;
            int textColor = Color.WHITE;
            int bg = 0xB3000000;
            switch (brand) {
                case B_YOUTUBE: label = "YouTube"; break;
                case B_NETFLIX: label = "NETFLIX"; textColor = 0xFFE50914; break;
                case B_PRIME: label = "prime video"; bg = 0xE600A8E1; break;
                case B_GLOBO: label = "Globoplay"; break;
                default: label = ""; break;
            }
            textPaint.setTypeface(Typeface.create("sans-serif-medium", Typeface.BOLD));
            float ts = Fx.dp(this, 13f);
            textPaint.setTextSize(ts);
            float tw = textPaint.measureText(label);
            float bw = tw + Fx.dp(this, brand == B_GLOBO ? 34f : 18f);
            paint.setColor(bg);
            c.drawRoundRect(new RectF(bx, by, bx + bw, by + bh), bh / 2, bh / 2, paint);

            float tx = bx + Fx.dp(this, 9f);
            if (brand == B_YOUTUBE) {
                // mini play icon
                float iw = Fx.dp(this, 16f), ih = Fx.dp(this, 11f);
                float iy = by + (bh - ih) / 2;
                paint.setColor(0xFFFF0000);
                c.drawRoundRect(new RectF(tx, iy, tx + iw, iy + ih), Fx.dp(this, 3f), Fx.dp(this, 3f), paint);
                paint.setColor(Color.WHITE);
                Path tri = new Path();
                tri.moveTo(tx + iw * 0.38f, iy + ih * 0.28f);
                tri.lineTo(tx + iw * 0.72f, iy + ih * 0.5f);
                tri.lineTo(tx + iw * 0.38f, iy + ih * 0.72f);
                tri.close();
                c.drawPath(tri, paint);
                tx += iw + Fx.dp(this, 5f);
            } else if (brand == B_GLOBO) {
                int[] cols = {0xFFE50914, 0xFFFFC400, 0xFF30D158, 0xFF0091FF};
                float dr = Fx.dp(this, 3.4f);
                float cy = by + bh / 2;
                for (int i = 0; i < 4; i++) {
                    paint.setColor(cols[i]);
                    float dx = tx + dr + i * (dr * 2 + Fx.dp(this, 2.5f));
                    c.drawCircle(dx, cy, dr, paint);
                }
                tx += dr * 2 * 4 + Fx.dp(this, 12f);
            }
            textPaint.setColor(textColor);
            float ty = by + bh / 2 - (textPaint.descent() + textPaint.ascent()) / 2;
            c.drawText(label, tx, ty, textPaint);
        }
    }

    /** Brand fallback tile used when the real app icon is unavailable. */
    static class BrandIcon extends View {
        private final int brand;
        private final Paint paint = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Paint tp = new Paint(Paint.ANTI_ALIAS_FLAG);
        BrandIcon(Context c, int brand) {
            super(c);
            this.brand = brand;
        }
        @Override protected void onDraw(Canvas c) {
            float w = getWidth(), h = getHeight();
            if (w <= 0) return;
            float r = Math.min(w, h) * 0.26f;
            RectF rect = new RectF(0, 0, w, h);
            switch (brand) {
                case B_YOUTUBE: {
                    paint.setColor(0xFFFFFFFF);
                    c.drawRoundRect(rect, r, r, paint);
                    float iw = w * 0.62f, ih = h * 0.44f;
                    RectF inner = new RectF((w - iw) / 2, (h - ih) / 2, (w + iw) / 2, (h + ih) / 2);
                    paint.setColor(0xFFFF0000);
                    c.drawRoundRect(inner, ih * 0.3f, ih * 0.3f, paint);
                    paint.setColor(Color.WHITE);
                    Path tri = new Path();
                    tri.moveTo(w * 0.44f, h * 0.36f);
                    tri.lineTo(w * 0.68f, h * 0.5f);
                    tri.lineTo(w * 0.44f, h * 0.64f);
                    tri.close();
                    c.drawPath(tri, paint);
                    break;
                }
                case B_NETFLIX: {
                    paint.setColor(0xFF000000);
                    c.drawRoundRect(rect, r, r, paint);
                    tp.setColor(0xFFE50914);
                    tp.setTypeface(Typeface.create("sans-serif-condensed", Typeface.BOLD));
                    tp.setTextSize(h * 0.52f);
                    tp.setTextAlign(Paint.Align.CENTER);
                    float ty = h / 2f - (tp.descent() + tp.ascent()) / 2f;
                    c.drawText("N", w / 2f, ty, tp);
                    break;
                }
                case B_SPOTIFY: {
                    paint.setColor(0xFF191414);
                    c.drawRoundRect(rect, r, r, paint);
                    paint.setColor(0xFF1DB954);
                    c.drawCircle(w / 2f, h / 2f, Math.min(w, h) * 0.34f, paint);
                    paint.setStyle(Paint.Style.STROKE);
                    paint.setStrokeWidth(Math.min(w, h) * 0.055f);
                    paint.setColor(0xFF191414);
                    for (int i = 0; i < 3; i++) {
                        float rr = Math.min(w, h) * (0.26f - i * 0.08f);
                        RectF arc = new RectF(w / 2f - rr, h / 2f - rr, w / 2f + rr, h / 2f + rr);
                        c.drawArc(arc, 200f, 140f, false, paint);
                    }
                    paint.setStyle(Paint.Style.FILL);
                    break;
                }
                case B_PLAY: {
                    paint.setColor(0xFFFFFFFF);
                    c.drawRoundRect(rect, r, r, paint);
                    Path tri = new Path();
                    float x0 = w * 0.30f, y0 = h * 0.24f, x1 = w * 0.74f, ym = h * 0.5f, y1 = h * 0.76f;
                    // four coloured segments (simplified Google Play mark)
                    tri.moveTo(x0, y0); tri.lineTo(x1, ym); tri.lineTo(x0, y1); tri.close();
                    paint.setColor(0xFF00D2FF);
                    c.drawPath(tri, paint);
                    Path top = new Path();
                    top.moveTo(x0, y0); top.lineTo(x1, ym); top.lineTo(w * 0.52f, h * 0.36f); top.close();
                    paint.setColor(0xFFFFCE00);
                    c.drawPath(top, paint);
                    Path bot = new Path();
                    bot.moveTo(x1, ym); bot.lineTo(x0, y1); bot.lineTo(w * 0.52f, h * 0.64f); bot.close();
                    paint.setColor(0xFFFF3A44);
                    c.drawPath(bot, paint);
                    Path mid = new Path();
                    mid.moveTo(w * 0.52f, h * 0.36f); mid.lineTo(x1, ym); mid.lineTo(w * 0.52f, h * 0.64f); mid.close();
                    paint.setColor(0xFF00F076);
                    c.drawPath(mid, paint);
                    break;
                }
                case B_PRIME: {
                    paint.setShader(new LinearGradient(0, 0, 0, h, 0xFF00B4E6, 0xFF0B4B7A, Shader.TileMode.CLAMP));
                    c.drawRoundRect(rect, r, r, paint);
                    paint.setShader(null);
                    tp.setColor(Color.WHITE);
                    tp.setTypeface(Typeface.create("sans-serif-medium", Typeface.BOLD));
                    tp.setTextSize(h * 0.30f);
                    tp.setTextAlign(Paint.Align.CENTER);
                    float ty = h / 2f - (tp.descent() + tp.ascent()) / 2f - h * 0.03f;
                    c.drawText("prime", w / 2f, ty, tp);
                    // smile arrow
                    paint.setStyle(Paint.Style.STROKE);
                    paint.setStrokeWidth(h * 0.045f);
                    paint.setColor(Color.WHITE);
                    RectF smile = new RectF(w * 0.24f, h * 0.52f, w * 0.76f, h * 0.86f);
                    c.drawArc(smile, 20f, 140f, false, paint);
                    paint.setStyle(Paint.Style.FILL);
                    break;
                }
                case B_GLOBO: {
                    paint.setColor(0xFF000000);
                    c.drawRoundRect(rect, r, r, paint);
                    int[] cols = {0xFFE50914, 0xFFFFC400, 0xFF30D158, 0xFF0091FF};
                    float dr = Math.min(w, h) * 0.085f;
                    for (int i = 0; i < 4; i++) {
                        paint.setColor(cols[i]);
                        float dx = w * 0.5f + (i - 1.5f) * dr * 3f;
                        c.drawCircle(dx, h * 0.5f, dr, paint);
                    }
                    break;
                }
                default:
                    paint.setColor(0xFF333333);
                    c.drawRoundRect(rect, r, r, paint);
                    break;
            }
        }
    }
}
