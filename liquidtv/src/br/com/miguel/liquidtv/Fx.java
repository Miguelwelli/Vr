package br.com.miguel.liquidtv;

import android.content.Context;
import android.content.res.AssetManager;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.LinearGradient;
import android.graphics.Paint;
import android.graphics.Path;
import android.graphics.PixelFormat;
import android.graphics.RectF;
import android.graphics.Shader;
import android.graphics.drawable.BitmapDrawable;
import android.graphics.drawable.Drawable;
import android.animation.Animator;
import android.animation.AnimatorListenerAdapter;
import android.animation.TimeInterpolator;
import android.animation.ValueAnimator;
import android.view.View;
import android.view.ViewOutlineProvider;
import android.view.ViewPropertyAnimator;
import android.view.ViewParent;

import java.io.IOException;
import java.io.InputStream;
import java.util.HashMap;

/** Visual helpers: Liquid Glass surfaces, iOS-style spring motion, bitmaps. */
public final class Fx {
    private Fx() {}

    // ---------- interpolators ----------
    /** Damped spring: overshoots slightly then settles — iOS-like. */
    public static final class Spring implements TimeInterpolator {
        private final float stiffness;
        private final float damping;
        public Spring(float stiffness, float damping) {
            this.stiffness = stiffness; this.damping = damping;
        }
        public float getInterpolation(float t) {
            float e = (float) Math.exp(-stiffness * t);
            return 1f - e * (float) Math.cos(damping * t);
        }
    }
    public static final Spring SPRING_SOFT = new Spring(6.0f, 11.0f);
    public static final Spring SPRING_SNAPPY = new Spring(9.0f, 15.0f);
    public static final Spring SPRING_BOUNCY = new Spring(4.5f, 9.0f);

    // ---------- units ----------
    public static float dp(Context c, float v) {
        float d = (c == null) ? 2.0f : c.getResources().getDisplayMetrics().density;
        return v * d;
    }
    public static float densityOf(Context c) {
        return (c == null) ? 2.0f : c.getResources().getDisplayMetrics().density;
    }
    public static float dp(View v, float value) {
        return value * v.getResources().getDisplayMetrics().density;
    }

    // ---------- colors ----------
    public static final int WHITE = 0xFFFFFFFF;
    public static final int TEXT_SECONDARY = 0xB3FFFFFF;
    public static final int TEXT_TERTIARY = 0x99FFFFFF;
    public static final int GREEN = 0xFF30D158;
    public static final int DARK = 0xFF101014;

    // ---------- shadow ----------
    public static void softShadow(final View v, final float radiusDp) {
        v.setOutlineProvider(new ViewOutlineProvider() {
            @Override public void getOutline(View view, android.graphics.Outline outline) {
                outline.setRoundRect(0, 0, view.getWidth(), view.getHeight(),
                        Fx.dp(view, radiusDp));
            }
        });
        v.setElevation(dp(v, 10f));
    }

    // ---------- animations ----------
    public static void animateScale(View v, float to, long dur, TimeInterpolator interp) {
        if (v == null) return;
        v.clearAnimation();
        ViewPropertyAnimator a = v.animate().scaleX(to).scaleY(to).setDuration(dur);
        if (interp != null) a.setInterpolator(interp);
        a.start();
    }

    public static void springScale(View v, float to) {
        animateScale(v, to, 420, SPRING_SNAPPY);
    }

    /** Standard TV focus juice: glass brightens, view springs up. */
    public static void focusFx(final View v, final float scaleTo) {
        v.setOnFocusChangeListener(new View.OnFocusChangeListener() {
            @Override public void onFocusChange(View view, boolean focused) {
                springScale(view, focused ? scaleTo : 1.0f);
                view.setElevation(dp(view, focused ? 22f : 10f));
                Drawable bg = view.getBackground();
                if (bg instanceof GlassDrawable) {
                    ((GlassDrawable) bg).setFocused(focused);
                }
            }
        });
    }

    /** Staggered iOS-style entrance for a list of views. */
    public static void staggerIn(final View[] views, int delayStepMs) {
        if (views == null) return;
        for (int i = 0; i < views.length; i++) {
            final View v = views[i];
            if (v == null) continue;
            v.setAlpha(0f);
            v.setTranslationY(dp(v, 26f));
            v.postDelayed(new Runnable() {
                @Override public void run() {
                    v.animate().alpha(1f).translationY(0f)
                            .setDuration(480).setInterpolator(SPRING_SOFT).start();
                }
            }, i * delayStepMs);
        }
    }

    public static void fadeScaleIn(View v, long dur) {
        v.setAlpha(0f);
        v.setScaleX(0.96f); v.setScaleY(0.96f);
        v.setTranslationY(dp(v, 24f));
        v.animate().alpha(1f).scaleX(1f).scaleY(1f).translationY(0f)
                .setDuration(dur).setInterpolator(SPRING_SOFT).start();
    }

    public static void fadeOut(final View v, final Runnable whenDone) {
        v.animate().alpha(0f).setDuration(160).setListener(new AnimatorListenerAdapter() {
            @Override public void onAnimationEnd(Animator a) {
                v.setAlpha(1f);
                if (whenDone != null) whenDone.run();
            }
        }).start();
    }

    // ---------- glass ----------
    public static GlassDrawable glass(float radiusDp) {
        return new GlassDrawable(radiusDp, false);
    }
    public static GlassDrawable glassFocused(float radiusDp) {
        return new GlassDrawable(radiusDp, true);
    }

    /** Liquid Glass surface: translucent gradient fill, specular sheen, bright rim. */
    public static class GlassDrawable extends Drawable {
        public float radiusDp;
        public boolean focused;
        public int fillTop = 0x45FFFFFF;
        public int fillBottom = 0x14FFFFFF;
        public Paint fillPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        public Paint sheenPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        public Paint strokePaint = new Paint(Paint.ANTI_ALIAS_FLAG);
        private float lastW = -1, lastH = -1;

        public GlassDrawable(float radiusDp, boolean focused) {
            this.radiusDp = radiusDp;
            this.focused = focused;
            setFocused(focused);
        }
        public void setFocused(boolean f) {
            focused = f;
            if (f) {
                fillTop = 0x66FFFFFF; fillBottom = 0x2EFFFFFF;
            } else {
                fillTop = 0x45FFFFFF; fillBottom = 0x14FFFFFF;
            }
            invalidateSelf();
        }
        @Override public void draw(Canvas c) {
            android.graphics.Rect b = getBounds();
            float w = b.width(), h = b.height();
            if (w <= 0 || h <= 0) return;
            float r = Math.min(dp(getDensityContext(), radiusDp), Math.min(w, h) * 0.5f);
            RectF rect = new RectF(b.left, b.top, b.right, b.bottom);
            if (w != lastW || h != lastH) {
                lastW = w; lastH = h;
                fillPaint.setShader(new LinearGradient(0, b.top, 0, b.bottom,
                        fillTop, fillBottom, Shader.TileMode.CLAMP));
            } else {
                fillPaint.setShader(new LinearGradient(0, b.top, 0, b.bottom,
                        fillTop, fillBottom, Shader.TileMode.CLAMP));
            }
            c.drawRoundRect(rect, r, r, fillPaint);
            // diagonal specular sheen
            sheenPaint.setShader(new LinearGradient(b.left - w * 0.2f, b.bottom,
                    b.left + w * 0.75f, b.top,
                    new int[]{0x00FFFFFF, 0x30FFFFFF, 0x00FFFFFF},
                    new float[]{0f, 0.45f, 0.8f}, Shader.TileMode.CLAMP));
            c.save();
            Path clip = new Path();
            clip.addRoundRect(rect, r, r, Path.Direction.CW);
            c.clipPath(clip);
            c.drawRect(rect, sheenPaint);
            c.restore();
            // bright rim (light catches top edge)
            float sw = dp(getDensityContext(), focused ? 2.6f : 1.2f);
            strokePaint.setStyle(Paint.Style.STROKE);
            strokePaint.setStrokeWidth(sw);
            strokePaint.setShader(new LinearGradient(0, b.top, 0, b.bottom,
                    focused ? 0xFFFFFFFF : 0xC8FFFFFF,
                    focused ? 0xB3FFFFFF : 0x40FFFFFF, Shader.TileMode.CLAMP));
            RectF srect = new RectF(b.left + sw / 2, b.top + sw / 2,
                    b.right - sw / 2, b.bottom - sw / 2);
            c.drawRoundRect(srect, r, r, strokePaint);
        }
        private Context densityContext;
        private Context getDensityContext() {
            return densityContext;
        }
        public void setDensityContext(Context ctx) { densityContext = ctx; }
        @Override public void setAlpha(int alpha) { fillPaint.setAlpha(alpha); }
        @Override public void setColorFilter(android.graphics.ColorFilter cf) {
            fillPaint.setColorFilter(cf);
        }
        @Override public int getOpacity() { return PixelFormat.TRANSLUCENT; }
    }

    public static GlassDrawable glassFor(View v, float radiusDp) {
        GlassDrawable g = new GlassDrawable(radiusDp, false);
        g.setDensityContext(v.getContext());
        return g;
    }

    // ---------- solid rounded ----------
    public static android.graphics.drawable.GradientDrawable solidRound(int color, float radiusDp, Context ctx) {
        android.graphics.drawable.GradientDrawable g =
                new android.graphics.drawable.GradientDrawable();
        g.setShape(android.graphics.drawable.GradientDrawable.RECTANGLE);
        g.setCornerRadius(dp(ctx, radiusDp));
        g.setColor(color);
        return g;
    }

    public static android.graphics.drawable.GradientDrawable gradientRound(int c1, int c2, float radiusDp, Context ctx) {
        android.graphics.drawable.GradientDrawable g =
                new android.graphics.drawable.GradientDrawable();
        g.setShape(android.graphics.drawable.GradientDrawable.RECTANGLE);
        g.setCornerRadius(dp(ctx, radiusDp));
        g.setColors(new int[]{c1, c2});
        g.setGradientType(android.graphics.drawable.GradientDrawable.LINEAR_GRADIENT);
        g.setOrientation(android.graphics.drawable.GradientDrawable.Orientation.TOP_BOTTOM);
        return g;
    }

    // ---------- bitmaps from assets ----------
    private static final HashMap<String, Bitmap> CACHE = new HashMap<String, Bitmap>();

    public static Bitmap assetBitmap(Context ctx, String name) {
        Bitmap b = CACHE.get(name);
        if (b != null) return b;
        InputStream is = null;
        try {
            is = ctx.getAssets().open(name);
            b = BitmapFactory.decodeStream(is);
        } catch (IOException e) {
            b = null;
        } finally {
            try { if (is != null) is.close(); } catch (IOException ignored) {}
        }
        if (b != null) CACHE.put(name, b);
        return b;
    }

    /** Center-crop an asset bitmap to exact target size (aspect-preserving). */
    public static Bitmap assetBitmapFit(Context ctx, String name, int tw, int th) {
        String key = name + "@" + tw + "x" + th;
        Bitmap cached = CACHE.get(key);
        if (cached != null) return cached;
        Bitmap src = assetBitmap(ctx, name);
        if (src == null) return null;
        if (src.getWidth() == tw && src.getHeight() == th) {
            CACHE.put(key, src);
            return src;
        }
        float scale = Math.max((float) tw / src.getWidth(), (float) th / src.getHeight());
        int sw = Math.round(src.getWidth() * scale);
        int sh = Math.round(src.getHeight() * scale);
        Bitmap scaled = Bitmap.createScaledBitmap(src, sw, sh, true);
        int x = (sw - tw) / 2, y = (sh - th) / 2;
        Bitmap out;
        try {
            out = Bitmap.createBitmap(scaled, x, y, tw, th);
        } catch (Exception e) {
            out = scaled;
        }
        if (out != scaled && scaled != src) scaled.recycle();
        CACHE.put(key, out);
        return out;
    }

    public static Drawable bitmapDrawableFit(Context ctx, String name, int tw, int th) {
        Bitmap b = assetBitmapFit(ctx, name, tw, th);
        if (b == null) return null;
        return new BitmapDrawable(ctx.getResources(), b);
    }

    // ---------- misc ----------
    public static void bringToFrontSafe(View v) {
        ViewParent p = v.getParent();
        if (p != null) v.bringToFront();
    }

    public static String formatTime(long ms) {
        if (ms < 0) ms = 0;
        long s = ms / 1000;
        long m = s / 60;
        long sec = s % 60;
        return m + ":" + (sec < 10 ? "0" : "") + sec;
    }

    public static int lighten(int color, float amt) {
        int r = Math.min(255, Math.round(Color.red(color) + (255 - Color.red(color)) * amt));
        int g = Math.min(255, Math.round(Color.green(color) + (255 - Color.green(color)) * amt));
        int b = Math.min(255, Math.round(Color.blue(color) + (255 - Color.blue(color)) * amt));
        return Color.rgb(r, g, b);
    }
}
