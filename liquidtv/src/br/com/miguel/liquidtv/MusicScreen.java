package br.com.miguel.liquidtv;

import android.animation.ValueAnimator;
import android.content.Context;
import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.graphics.LinearGradient;
import android.graphics.Paint;
import android.graphics.RadialGradient;
import android.graphics.RectF;
import android.graphics.Shader;
import android.graphics.Typeface;
import android.media.AudioManager;
import android.view.Gravity;
import android.view.KeyEvent;
import android.view.MotionEvent;
import android.view.View;
import android.view.ViewGroup;
import android.view.animation.LinearInterpolator;
import android.widget.FrameLayout;
import android.widget.ImageView;
import android.widget.LinearLayout;
import android.widget.TextView;

import java.util.Random;

/** Full-screen now-playing experience (Apple Music style). */
public class MusicScreen extends BaseScreen {

    private TextView titleTv, artistTv, posTv, durTv, nextLabel, nextValue, clockTv;
    private ImageView albumImg;
    private WaveformView waveform;
    private SeekBarView seekBar;
    private IconView playIcon;
    private IconView shuffleIcon, repeatIcon, volumeIcon;
    private FrameLayout playBtn;
    private Bitmap lastArtwork;
    private boolean lastWasRealArt = false;
    private int prevVolume = -1;

    public MusicScreen(Context ctx) {
        super(ctx);
        setBackgroundColor(0xFF141433);
        buildBackground();
        buildTopBar();
        buildContent();
        Player.get().addListener(new Player.Listener() {
            @Override public void onStateChanged() { sync(); }
        });
    }

    // ---------------- background ----------------
    private void buildBackground() {
        BgView bg = new BgView(getContext());
        addAt(bg, 0f, 0f, 1f, 1f);
    }

    static class BgView extends View {
        private final Paint paint = new Paint(Paint.ANTI_ALIAS_FLAG);
        BgView(Context c) { super(c); }
        @Override protected void onDraw(Canvas c) {
            float w = getWidth(), h = getHeight();
            if (w <= 0) return;
            paint.setShader(new LinearGradient(0, 0, w * 0.4f, h,
                    new int[]{0xFF1B2A7A, 0xFF2A1A6E, 0xFF3A1030, 0xFF12082E},
                    new float[]{0f, 0.4f, 0.75f, 1f}, Shader.TileMode.CLAMP));
            c.drawRect(0, 0, w, h, paint);
            glow(c, w * 0.16f, h * 0.55f, w * 0.42f, 0xFF2E5BFF);
            glow(c, w * 0.86f, h * 0.22f, w * 0.40f, 0xFFFF2E63);
            glow(c, w * 0.62f, h * 0.95f, w * 0.45f, 0xFF5E2EFF);
            glow(c, w * 0.30f, h * 0.12f, w * 0.30f, 0xFF00A8E1);
        }
        private void glow(Canvas c, float x, float y, float r, int color) {
            int a = (color >> 24) & 0xFF;
            int rgb = color & 0xFFFFFF;
            paint.setShader(new RadialGradient(x, y, r,
                    new int[]{(rgb) | (0x59 << 24), (rgb) | (0x00 << 24)},
                    new float[]{0f, 1f}, Shader.TileMode.CLAMP));
            c.drawRect(0, 0, getWidth(), getHeight(), paint);
        }
    }

    // ---------------- top bar ----------------
    private void buildTopBar() {
        // profile pill (left)
        FrameLayout pill = new FrameLayout(getContext());
        pill.setBackground(Fx.glassFor(pill, 999f));
        LinearLayout row = new LinearLayout(getContext());
        row.setOrientation(LinearLayout.HORIZONTAL);
        row.setGravity(Gravity.CENTER_VERTICAL);
        int pad = Math.round(Fx.dp(getContext(), 6f));
        row.setPadding(pad, pad, Math.round(Fx.dp(getContext(), 14f)), pad);
        HomeScreen.AvatarView av = new HomeScreen.AvatarView(getContext());
        int avs = Math.round(Fx.dp(getContext(), 36f));
        av.setLayoutParams(new LinearLayout.LayoutParams(avs, avs));
        av.setColors(Store.profileColor(getContext()));
        av.setLetter(firstLetter());
        row.addView(av);
        TextView name = text("Olá, " + Store.profileName(getContext()), Fx.WHITE, 0.0165f, true);
        LinearLayout.LayoutParams nlp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        nlp.leftMargin = Math.round(Fx.dp(getContext(), 10f));
        name.setLayoutParams(nlp);
        row.addView(name);
        pill.addView(row);
        pill.setFocusable(true);
        Fx.focusFx(pill, 1.06f);
        pill.setOnClickListener(new View.OnClickListener() {
            @Override public void onClick(View v) {
                if (activity != null) activity.showScreen(MainActivity.SCREEN_HOME);
            }
        });
        addAt(pill, 0.018f, 0.026f, 0.150f, 0.064f);

        // center pill: back | home
        FrameLayout center = new FrameLayout(getContext());
        center.setBackground(Fx.glassFor(center, 999f));
        LinearLayout crow = new LinearLayout(getContext());
        crow.setOrientation(LinearLayout.HORIZONTAL);
        crow.setGravity(Gravity.CENTER);
        FrameLayout backBtn = centerIconBtn(IconView.BACK);
        backBtn.setOnClickListener(new View.OnClickListener() {
            @Override public void onClick(View v) {
                if (activity != null) activity.showScreen(MainActivity.SCREEN_HOME);
            }
        });
        crow.addView(backBtn);
        View div = divider();
        crow.addView(div);
        FrameLayout homeBtn = centerIconBtn(IconView.HOME);
        homeBtn.setOnClickListener(new View.OnClickListener() {
            @Override public void onClick(View v) {
                if (activity != null) activity.showScreen(MainActivity.SCREEN_HOME);
            }
        });
        crow.addView(homeBtn);
        center.addView(crow);
        addAt(center, 0.459f, 0.026f, 0.084f, 0.064f);

        // clock pill (right)
        FrameLayout clockPill = new FrameLayout(getContext());
        clockPill.setBackground(Fx.glassFor(clockPill, 999f));
        LinearLayout krow = new LinearLayout(getContext());
        krow.setOrientation(LinearLayout.HORIZONTAL);
        krow.setGravity(Gravity.CENTER);
        clockTv = text("12:32", Fx.WHITE, 0.0165f, true);
        krow.addView(clockTv);
        IconView menuIv = new IconView(getContext(), IconView.MENU);
        menuIv.setIconColor(Fx.WHITE);
        int mpx = Math.round(Fx.dp(getContext(), 20f));
        LinearLayout.LayoutParams mlp = new LinearLayout.LayoutParams(mpx, mpx);
        mlp.leftMargin = Math.round(Fx.dp(getContext(), 10f));
        menuIv.setLayoutParams(mlp);
        krow.addView(menuIv);
        clockPill.addView(krow);
        clockPill.setFocusable(true);
        clockPill.setOnClickListener(new View.OnClickListener() {
            @Override public void onClick(View v) {
                if (activity != null) activity.showScreen(MainActivity.SCREEN_SETTINGS);
            }
        });
        Fx.focusFx(clockPill, 1.06f);
        addAt(clockPill, 0.881f, 0.026f, 0.100f, 0.064f);
        pendingClock = clockTv;
    }
    private TextView pendingClock;

    public void bindActivity(MainActivity a) {
        if (pendingClock != null) a.registerClock(pendingClock);
    }

    private String firstLetter() {
        String n = Store.profileName(getContext());
        return (n != null && n.length() > 0) ? String.valueOf(n.charAt(0)).toUpperCase() : "M";
    }

    private View divider() {
        View d = new View(getContext());
        d.setBackgroundColor(0x40FFFFFF);
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(
                Math.max(1, Math.round(Fx.dp(getContext(), 1f))),
                Math.round(Fx.dp(getContext(), 22f)));
        lp.leftMargin = Math.round(Fx.dp(getContext(), 6f));
        lp.rightMargin = Math.round(Fx.dp(getContext(), 6f));
        d.setLayoutParams(lp);
        return d;
    }

    private FrameLayout centerIconBtn(int type) {
        FrameLayout b = new FrameLayout(getContext());
        int sz = Math.round(Fx.dp(getContext(), 40f));
        b.setLayoutParams(new LinearLayout.LayoutParams(sz, sz));
        b.setFocusable(true);
        IconView iv = new IconView(getContext(), type);
        iv.setIconColor(Fx.WHITE);
        int ip = Math.round(Fx.dp(getContext(), 20f));
        FrameLayout.LayoutParams lp = new FrameLayout.LayoutParams(ip, ip);
        lp.gravity = Gravity.CENTER;
        iv.setLayoutParams(lp);
        b.addView(iv);
        Fx.focusFx(b, 1.15f);
        return b;
    }

    // ---------------- content ----------------
    private void buildContent() {
        albumImg = new ImageView(getContext());
        albumImg.setScaleType(ImageView.ScaleType.CENTER_CROP);
        Bitmap album = Fx.assetBitmap(getContext(), "album.jpg");
        albumImg.setImageBitmap(album);
        albumImg.setOutlineProvider(new android.view.ViewOutlineProvider() {
            @Override public void getOutline(View v, android.graphics.Outline o) {
                float r = Math.min(v.getWidth(), v.getHeight()) * 0.045f;
                o.setRoundRect(0, 0, v.getWidth(), v.getHeight(), r);
            }
        });
        albumImg.setClipToOutline(true);
        albumImg.setElevation(Fx.dp(albumImg, 24f));
        addAt(albumImg, 0.092f, 0.226f, 0.331f, 0.578f);

        titleTv = text("Na Laje", Fx.WHITE, 0.057f, true);
        titleTv.setTypeface(Typeface.create("sans-serif-medium", Typeface.BOLD));
        addAt(titleTv, 0.476f, 0.258f, 0.47f, 0.110f);

        artistTv = text("Nilo · Busca", Fx.TEXT_SECONDARY, 0.0255f, false);
        addAt(artistTv, 0.476f, 0.384f, 0.47f, 0.055f);

        waveform = new WaveformView(getContext());
        addAt(waveform, 0.476f, 0.486f, 0.456f, 0.080f);

        seekBar = new SeekBarView(getContext());
        seekBar.setFocusable(true);
        addAt(seekBar, 0.476f, 0.590f, 0.456f, 0.042f);

        posTv = text("1:14", Fx.TEXT_SECONDARY, 0.0135f, false);
        addAt(posTv, 0.476f, 0.638f, 0.10f, 0.032f);
        durTv = text("3:42", Fx.TEXT_SECONDARY, 0.0135f, false);
        durTv.setGravity(Gravity.RIGHT);
        addAt(durTv, 0.820f, 0.638f, 0.112f, 0.032f);

        buildControls();

        nextLabel = text("A Seguir", Fx.TEXT_SECONDARY, 0.0155f, true);
        nextLabel.setTypeface(Typeface.create("sans-serif-medium", Typeface.BOLD));
        addAt(nextLabel, 0.476f, 0.826f, 0.3f, 0.036f);
        nextValue = text("Letra / Let's go...", Fx.WHITE, 0.0175f, false);
        addAt(nextValue, 0.476f, 0.860f, 0.44f, 0.040f);

        sync();
    }

    private void buildControls() {
        LinearLayout row = new LinearLayout(getContext());
        row.setOrientation(LinearLayout.HORIZONTAL);
        row.setGravity(Gravity.CENTER_VERTICAL);

        FrameLayout prev = glassBtn(IconView.PREV, 54f, 26f);
        prev.setOnClickListener(new View.OnClickListener() {
            @Override public void onClick(View v) { Player.get().prev(); }
        });
        row.addView(prev);

        // play (big white)
        playBtn = new FrameLayout(getContext());
        int psz = Math.round(Fx.dp(getContext(), 76f));
        LinearLayout.LayoutParams plp = new LinearLayout.LayoutParams(psz, psz);
        int m14 = Math.round(Fx.dp(getContext(), 14f));
        plp.leftMargin = m14; plp.rightMargin = m14;
        playBtn.setLayoutParams(plp);
        playBtn.setBackground(Fx.gradientRound(0xFFFFFFFF, 0xFFE6E6EE, 999f, getContext()));
        playBtn.setFocusable(true);
        playIcon = new IconView(getContext(), IconView.PAUSE);
        playIcon.setIconColor(Fx.DARK);
        int pip = Math.round(Fx.dp(getContext(), 34f));
        FrameLayout.LayoutParams piplp = new FrameLayout.LayoutParams(pip, pip);
        piplp.gravity = Gravity.CENTER;
        playIcon.setLayoutParams(piplp);
        playBtn.addView(playIcon);
        Fx.focusFx(playBtn, 1.10f);
        playBtn.setElevation(Fx.dp(playBtn, 14f));
        playBtn.setOnClickListener(new View.OnClickListener() {
            @Override public void onClick(View v) { Player.get().toggle(); }
        });
        row.addView(playBtn);

        FrameLayout next = glassBtn(IconView.NEXT, 54f, 26f);
        next.setOnClickListener(new View.OnClickListener() {
            @Override public void onClick(View v) { Player.get().next(); }
        });
        row.addView(next);

        shuffleIcon = addToggle(row, IconView.SHUFFLE, false);
        repeatIcon = addToggle(row, IconView.REPEAT, false);

        FrameLayout vol = glassBtn(IconView.VOLUME, 54f, 26f);
        volumeIcon = (IconView) vol.getTag();
        vol.setOnClickListener(new View.OnClickListener() {
            @Override public void onClick(View v) { toggleMute(); }
        });
        LinearLayout.LayoutParams vlp = (LinearLayout.LayoutParams) vol.getLayoutParams();
        if (vlp != null) vlp.leftMargin = m14;
        row.addView(vol);

        addAt(row, 0.476f, 0.696f, 0.456f, 0.098f);
    }

    private IconView addToggle(LinearLayout row, int type, boolean state) {
        FrameLayout b = glassBtn(type, 54f, 26f);
        final IconView iv = (IconView) b.getTag();
        final int t = type;
        b.setOnClickListener(new View.OnClickListener() {
            @Override public void onClick(View v) {
                Player p = Player.get();
                if (t == IconView.SHUFFLE) p.shuffle = !p.shuffle;
                else p.repeat = !p.repeat;
                sync();
            }
        });
        LinearLayout.LayoutParams lp = (LinearLayout.LayoutParams) b.getLayoutParams();
        if (lp != null) lp.leftMargin = Math.round(Fx.dp(getContext(), 14f));
        row.addView(b);
        return iv;
    }

    /** Glass circle button; its IconView is stored as tag. */
    private FrameLayout glassBtn(int iconType, float sizeDp, float iconDp) {
        FrameLayout btn = new FrameLayout(getContext());
        int px = Math.round(Fx.dp(getContext(), sizeDp));
        btn.setLayoutParams(new LinearLayout.LayoutParams(px, px));
        btn.setBackground(Fx.glassFor(btn, sizeDp / 2f));
        btn.setFocusable(true);
        IconView iv = new IconView(getContext(), iconType);
        iv.setIconColor(Fx.WHITE);
        int ip = Math.round(Fx.dp(getContext(), iconDp));
        FrameLayout.LayoutParams lp = new FrameLayout.LayoutParams(ip, ip);
        lp.gravity = Gravity.CENTER;
        iv.setLayoutParams(lp);
        btn.addView(iv);
        btn.setTag(iv);
        Fx.focusFx(btn, 1.12f);
        return btn;
    }

    private void toggleMute() {
        try {
            AudioManager am = (AudioManager) getContext().getSystemService(Context.AUDIO_SERVICE);
            if (am == null) return;
            Player p = Player.get();
            if (!p.muted) {
                prevVolume = am.getStreamVolume(AudioManager.STREAM_MUSIC);
                am.setStreamVolume(AudioManager.STREAM_MUSIC, 0, 0);
                p.muted = true;
            } else {
                am.setStreamVolume(AudioManager.STREAM_MUSIC,
                        prevVolume > 0 ? prevVolume : am.getStreamMaxVolume(AudioManager.STREAM_MUSIC) / 2, 0);
                p.muted = false;
            }
        } catch (Throwable ignored) {}
        sync();
    }

    private void sync() {
        Player p = Player.get();
        if (titleTv != null) titleTv.setText(p.title);
        if (artistTv != null) artistTv.setText(p.artist);
        if (posTv != null) posTv.setText(Fx.formatTime(p.positionMs));
        if (durTv != null) durTv.setText(Fx.formatTime(p.durationMs));
        if (playIcon != null) playIcon.setType(p.playing ? IconView.PAUSE : IconView.PLAY);
        if (seekBar != null) seekBar.setFraction(p.durationMs > 0
                ? (float) p.positionMs / (float) p.durationMs : 0f);
        if (waveform != null) waveform.setPlaying(p.playing);
        if (nextValue != null) nextValue.setText(p.nextHint());
        if (shuffleIcon != null) shuffleIcon.setIconColor(p.shuffle ? 0xFF30D158 : 0xB3FFFFFF);
        if (repeatIcon != null) repeatIcon.setIconColor(p.repeat ? 0xFF30D158 : 0xB3FFFFFF);
        if (volumeIcon != null) volumeIcon.setIconColor(p.muted ? 0x80FFFFFF : 0xFFFFFFFF);
        // artwork
        if (albumImg != null) {
            if (p.realSession && p.artwork != null && p.artwork != lastArtwork) {
                albumImg.setImageBitmap(p.artwork);
                lastArtwork = p.artwork; lastWasRealArt = true;
            } else if (lastWasRealArt && !p.realSession) {
                albumImg.setImageBitmap(Fx.assetBitmap(getContext(), "album.jpg"));
                lastArtwork = null; lastWasRealArt = false;
            }
        }
        updatePulse();
    }

    // album gentle pulse while playing
    private ValueAnimator pulseAnim;
    private void updatePulse() {
        boolean should = Player.get().playing && isShown() && albumImg != null;
        if (should && pulseAnim == null) {
            pulseAnim = ValueAnimator.ofFloat(0f, 1f);
            pulseAnim.setDuration(2400);
            pulseAnim.setRepeatCount(ValueAnimator.INFINITE);
            pulseAnim.setInterpolator(new LinearInterpolator());
            pulseAnim.addUpdateListener(new ValueAnimator.AnimatorUpdateListener() {
                @Override public void onAnimationUpdate(ValueAnimator a) {
                    float t = ((Float) a.getAnimatedValue()).floatValue();
                    if (!Player.get().playing || !isShown()) {
                        if (albumImg != null) { albumImg.setScaleX(1f); albumImg.setScaleY(1f); }
                        return;
                    }
                    float s = 1f + 0.014f * (float) Math.sin(t * Math.PI * 2);
                    if (albumImg != null) { albumImg.setScaleX(s); albumImg.setScaleY(s); }
                }
            });
            pulseAnim.start();
        } else if (!should && pulseAnim != null) {
            pulseAnim.cancel(); pulseAnim = null;
            if (albumImg != null) { albumImg.setScaleX(1f); albumImg.setScaleY(1f); }
        }
    }

    @Override public void onShow() {
        Player.get().attachReal(getContext());
        sync();
        if (playBtn != null) {
            playBtn.post(new Runnable() {
                @Override public void run() { playBtn.requestFocus(); }
            });
        }
        fadeInChildren();
    }

    private void fadeInChildren() {
        View[] views = new View[]{
                albumImg, titleTv, artistTv, waveform, seekBar, nextLabel, nextValue};
        Fx.staggerIn(views, 60);
    }

    // ================= waveform =================
    static class WaveformView extends View {
        private final float[] pattern;
        private float phase = 0f;
        private boolean playing = false;
        private ValueAnimator anim;
        private boolean animRunning = false;
        private final Paint paint = new Paint(Paint.ANTI_ALIAS_FLAG);
        WaveformView(Context c) {
            super(c);
            int n = 72;
            pattern = new float[n];
            Random rnd = new Random(1234);
            for (int i = 0; i < n; i++) {
                float env = 0.35f + 0.65f * Math.abs((float) Math.sin(i * 0.11f));
                pattern[i] = Math.max(0.08f, Math.min(1f, env * (0.55f + rnd.nextFloat() * 0.45f)));
            }
        }
        void setPlaying(boolean p) {
            playing = p;
            if (p && !animRunning) {
                if (anim == null) {
                    anim = ValueAnimator.ofFloat(0f, 1f);
                    anim.setDuration(1600);
                    anim.setRepeatCount(ValueAnimator.INFINITE);
                    anim.setInterpolator(new LinearInterpolator());
                    anim.addUpdateListener(new ValueAnimator.AnimatorUpdateListener() {
                        @Override public void onAnimationUpdate(ValueAnimator a) {
                            phase = ((Float) a.getAnimatedValue()).floatValue() * (float) (Math.PI * 4);
                            invalidate();
                        }
                    });
                }
                anim.start();
                animRunning = true;
            } else if (!p && animRunning) {
                anim.cancel(); animRunning = false; invalidate();
            }
        }
        private boolean isAttachedToWindowCompat() {
            return getWindowToken() != null;
        }
        @Override protected void onAttachedToWindow() {
            super.onAttachedToWindow();
            if (playing && anim == null) setPlaying(true);
        }
        @Override protected void onDetachedFromWindow() {
            super.onDetachedFromWindow();
            if (animRunning && anim != null) { anim.cancel(); animRunning = false; }
        }
        @Override protected void onDraw(Canvas c) {
            float w = getWidth(), h = getHeight();
            if (w <= 0) return;
            int n = pattern.length;
            float barW = Math.max(2f, Fx.dp(this, 3f));
            float gap = (w - n * barW) / Math.max(1, n - 1);
            float cy = h / 2f;
            float prog = Player.get().durationMs > 0
                    ? (float) Player.get().positionMs / (float) Player.get().durationMs : 0f;
            for (int i = 0; i < n; i++) {
                float mod = playing
                        ? 0.75f + 0.25f * (float) Math.sin(phase + i * 0.55f)
                        : 1f;
                float bh = h * pattern[i] * mod;
                float x = i * (barW + gap);
                boolean done = (i / (float) n) <= prog;
                paint.setColor(done ? 0xE6FFFFFF : 0x59FFFFFF);
                c.drawRoundRect(new RectF(x, cy - bh / 2, x + barW, cy + bh / 2),
                        barW / 2, barW / 2, paint);
            }
        }
    }

    // ================= seek bar =================
    static class SeekBarView extends View {
        private float frac = 0f;
        private final Paint track = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Paint fillP = new Paint(Paint.ANTI_ALIAS_FLAG);
        SeekBarView(Context c) {
            super(c);
            setOnKeyListener(new View.OnKeyListener() {
                @Override public boolean onKey(View v, int keyCode, KeyEvent event) {
                    if (event.getAction() != KeyEvent.ACTION_DOWN) return false;
                    if (keyCode == KeyEvent.KEYCODE_DPAD_LEFT) { Player.get().seekBy(-10000); return true; }
                    if (keyCode == KeyEvent.KEYCODE_DPAD_RIGHT) { Player.get().seekBy(10000); return true; }
                    if (keyCode == KeyEvent.KEYCODE_DPAD_CENTER || keyCode == KeyEvent.KEYCODE_ENTER) {
                        Player.get().toggle(); return true;
                    }
                    return false;
                }
            });
        }
        void setFraction(float f) { frac = Math.max(0f, Math.min(1f, f)); invalidate(); }
        @Override protected void onDraw(Canvas c) {
            float w = getWidth(), h = getHeight();
            if (w <= 0) return;
            float th = Fx.dp(this, isFocused() ? 7f : 5f);
            float cy = h / 2f;
            track.setColor(isFocused() ? 0x66FFFFFF : 0x40FFFFFF);
            c.drawRoundRect(new RectF(0, cy - th / 2, w, cy + th / 2), th / 2, th / 2, track);
            fillP.setColor(0xFFFFFFFF);
            float fw = w * frac;
            if (fw > th) c.drawRoundRect(new RectF(0, cy - th / 2, fw, cy + th / 2), th / 2, th / 2, fillP);
            float kr = Fx.dp(this, isFocused() ? 11f : 9f);
            // knob shadow
            fillP.setColor(0x40000000);
            c.drawCircle(fw, cy + Fx.dp(this, 2f), kr, fillP);
            fillP.setColor(0xFFFFFFFF);
            c.drawCircle(fw, cy, kr, fillP);
        }
        @Override public boolean onTouchEvent(MotionEvent e) {
            if (e.getAction() == MotionEvent.ACTION_DOWN || e.getAction() == MotionEvent.ACTION_MOVE) {
                float f = Math.max(0f, Math.min(1f, e.getX() / Math.max(1, getWidth())));
                Player p = Player.get();
                p.seekTo((long) (f * p.durationMs));
                requestFocus();
                return true;
            }
            return super.onTouchEvent(e);
        }
    }
}
