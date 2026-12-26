package br.lume.tv;

import static br.lume.tv.Catalog.*;

import android.content.*;
import android.graphics.*;
import android.graphics.drawable.Drawable;
import android.util.LruCache;

import java.util.*;
import java.util.concurrent.*;

// Rasterize each card once. An icon is never decoded in the drawing loop.
final class Artwork {
    // 255x155 = tamanho físico do card (170x103 virtuais) numa TV 1080p.
    static final int W = 255, H = 155;

    static final class Card {
        Bitmap art, icon;
        int tint;
    }

    final Context ctx;
    final ExecutorService worker;
    final Runnable ready;
    final android.os.Handler ui = new android.os.Handler(android.os.Looper.getMainLooper());
    final HashSet<String> loading = new HashSet<>();
    final LruCache<String, Card> apps;
    final Card[] tools = new Card[8];
    // Índices 0..3 são os papéis de parede da galeria; o índice 4 é o gradiente "Azul Lume",
    // que não tem bitmap e por isso nunca é pré-carregado.
    static final int THEMES = 5;
    final Bitmap[] backgrounds = new Bitmap[THEMES],
            fog = new Bitmap[THEMES],
            preview = new Bitmap[THEMES];
    int epoch;
    volatile boolean closed;
    final boolean low;

    Artwork(Context context, ExecutorService worker, boolean low, Runnable ready) {
        ctx = context;
        this.worker = worker;
        this.low = low;
        this.ready = ready;
        apps =
                new LruCache<String, Card>(low ? 4096 : 8192) {
                    @Override
                    protected int sizeOf(String key, Card card) {
                        int bytes = 0;
                        if (card.art != null) bytes += card.art.getByteCount();
                        if (card.icon != null) bytes += card.icon.getByteCount();
                        return Math.max(1, bytes / 1024);
                    }
                };
        for (int i = 0; i < 8; i++) {
            try {
                tools[i] = make(new Item(i));
            } catch (Throwable ignored) {
                tools[i] = new Card();
            }
        }
    }

    void previews() {
        if (preview[0] != null || !loading.add("wallPreviews")) return;
        try { worker.execute(
                () -> {
                  try {
                    BitmapFactory.Options opt = new BitmapFactory.Options();
                    opt.inSampleSize = 8;
                    opt.inPreferredConfig = Bitmap.Config.RGB_565;
                    Bitmap[] batch = new Bitmap[4];
                    for (int i = 0; i < 4; i++)
                        batch[i] = BitmapFactory.decodeResource(ctx.getResources(), SKIES[i], opt);
                    ui
                            .post(
                                    () -> {
                                        if (closed) return;
                                        loading.remove("wallPreviews");
                                        System.arraycopy(batch, 0, preview, 0, 4);
                                        ready.run();
                                    });
                  } catch (Throwable ignored) {
                    ui
                            .post(() -> loading.remove("wallPreviews"));
                  }
                }); } catch (Throwable e) { loading.remove("wallPreviews"); }
    }

    void preload(final int index) {
        if (index < 0 || index >= SKIES.length) return;
        if (backgrounds[index] != null || !loading.add("wall" + index)) return;
        try { worker.execute(
                () -> {
                  try {
                    BitmapFactory.Options opt = new BitmapFactory.Options();
                    opt.inSampleSize = ctx.getResources().getDisplayMetrics().widthPixels <= 720 ? 2 : 1;
                    opt.inPreferredConfig = Bitmap.Config.RGB_565;
                    Bitmap img =
                            BitmapFactory.decodeResource(ctx.getResources(), SKIES[index], opt);
                    if (img == null) {
                        ui
                                .post(() -> loading.remove("wall" + index));
                        return;
                    }
                    Bitmap small = Bitmap.createScaledBitmap(img, 48, 27, true);
                    int[] src = new int[48 * 27], dst = new int[48 * 27];
                    small.getPixels(src, 0, 48, 0, 0, 48, 27);
                    // Small separable approximation to the defocused layer used below the glass.
                    for (int n = 0; n < 4; n++) {
                        for (int y = 0; y < 27; y++)
                            for (int x = 0; x < 48; x++) {
                                int r = 0, g = 0, b = 0;
                                for (int v = -2; v <= 2; v++) {
                                    int pixel =
                                            src[
                                                    n % 2 == 0
                                                            ? y * 48
                                                                    + Math.max(
                                                                            0, Math.min(47, x + v))
                                                            : Math.max(0, Math.min(26, y + v)) * 48
                                                                    + x];
                                    r += Color.red(pixel);
                                    g += Color.green(pixel);
                                    b += Color.blue(pixel);
                                }
                                dst[y * 48 + x] = Color.rgb(r / 5, g / 5, b / 5);
                            }
                        int[] tmp = src;
                        src = dst;
                        dst = tmp;
                    }
                    Bitmap blur = Bitmap.createBitmap(src, 48, 27, Bitmap.Config.RGB_565);
                    small.recycle();
                    ui
                            .post(
                                    () -> {
                                        if (closed) return;
                                        loading.remove("wall" + index);
                                        backgrounds[index] = img;
                                        fog[index] = blur;
                                        ready.run();
                                    });
                  } catch (Throwable ignored) {
                    ui
                            .post(() -> loading.remove("wall" + index));
                  }
                }); } catch (Throwable e) { loading.remove("wall" + index); }
    }

    Card get(Item item) {
        if (item == null) return null;
        if (item.type >= 0) return item.type < tools.length ? tools[item.type] : null;
        Card hit = apps.get(item.id);
        if (hit == null && !closed && loading.add(item.id)) {
            int generation = epoch;
            try { worker.execute(
                    () -> {
                        if (closed) return;
                        Card card;
                        try {
                            card = make(item);
                        } catch (Throwable e) {
                            card = new Card();
                        }
                        final Card result = card;
                        ui
                                .post(
                                        () -> {
                                            if (closed || generation != epoch) return;
                                            loading.remove(item.id);
                                            apps.put(item.id, result);
                                            ready.run();
                                        });
                    }); } catch (Throwable e) { loading.remove(item.id); }
        }
        return hit;
    }

    void clear() {
        epoch++;
        apps.evictAll();
        for (java.util.Iterator<String> it = loading.iterator(); it.hasNext();) if (!it.next().startsWith("wall")) it.remove();
    }

    void trim(int background) {
        for (int i = 0; i < backgrounds.length; i++)
            if (i != background) {
                if (backgrounds[i] != null) backgrounds[i].recycle();
                if (fog[i] != null) fog[i].recycle();
                backgrounds[i] = null;
                fog[i] = null;
            }
        releasePreviews();
        apps.trimToSize(low ? 1024 : 2048);
    }

    void releasePreviews() {
        for (int i = 0; i < preview.length; i++) {
            if (preview[i] != null) preview[i].recycle();
            preview[i] = null;
        }
        loading.remove("wallPreviews");
    }

    private Bitmap raster(Drawable d, int w, int h) {
        if (d == null) return null;
        Bitmap b = Bitmap.createBitmap(w, h, Bitmap.Config.ARGB_8888);
        d.setBounds(0, 0, w, h);
        d.draw(new Canvas(b));
        return b;
    }

    private Card make(Item item) {
        Card result = new Card();
        Bitmap banner = null;
        int[] colors;
        IconTheme theme = IconTheme.forItem(item);
        if (theme != null) {
            colors = theme.colors;
            try {
                result.icon = BitmapFactory.decodeResource(ctx.getResources(), theme.glyph);
            } catch (Throwable ignored) {
                result.icon = null;
            }
        } else {
            try {
                Drawable d = item.info.activityInfo.loadBanner(ctx.getPackageManager());
                if (d != null && d.getIntrinsicWidth() > d.getIntrinsicHeight() * 1.34f)
                    banner = raster(d, W, H);
            } catch (RuntimeException ignored) {
            }
            try {
                Drawable icon = item.info.loadIcon(ctx.getPackageManager());
                result.icon = raster(icon, 148, 148);
            } catch (RuntimeException ignored) {
            }
            Bitmap sample = banner != null ? banner : result.icon;
            float[] hsv = {210f, .42f, .65f}, tmp = new float[3];
            float sx = 0, sy = 0, weight = 0;
            if (sample != null) {
                for (int x = 4; x < sample.getWidth(); x += 11)
                    for (int y = 4; y < sample.getHeight(); y += 11) {
                        int color = sample.getPixel(x, y);
                        if (Color.alpha(color) < 160) continue;
                        Color.colorToHSV(color, tmp);
                        float f = tmp[1] * tmp[1] * tmp[2];
                        sx += Math.cos(Math.toRadians(tmp[0])) * f;
                        sy += Math.sin(Math.toRadians(tmp[0])) * f;
                        weight += f;
                    }
            }
            if (weight > 1) hsv[0] = (float) (Math.toDegrees(Math.atan2(sy, sx)) + 360) % 360;
            colors =
                    new int[] {
                        Color.HSVToColor(new float[] {hsv[0], .52f, .91f}),
                        Color.HSVToColor(new float[] {hsv[0], .73f, .73f}),
                        Color.HSVToColor(new float[] {(hsv[0] + 12) % 360, .82f, .53f})
                    };
        }
        result.tint = colors[0];
        Bitmap bm = Bitmap.createBitmap(W, H, Bitmap.Config.ARGB_8888);
        Canvas c = new Canvas(bm);
        Paint p = new Paint(Paint.ANTI_ALIAS_FLAG | Paint.FILTER_BITMAP_FLAG);
        RectF r = new RectF(1, 1, W - 1, H - 1);
        float radius = 20;
        if (banner != null)
            p.setShader(new BitmapShader(banner, Shader.TileMode.CLAMP, Shader.TileMode.CLAMP));
        else
            p.setShader(
                    new LinearGradient(
                            0, 0, 12, H, colors, new float[] {0, .60f, 1}, Shader.TileMode.CLAMP));
        c.drawRoundRect(r, radius, radius, p);
        p.setShader(null);
        if (banner == null && result.icon != null) {
            float h = theme == null ? 105 : theme.height * (H / 186f);
            float w = h * result.icon.getWidth() / result.icon.getHeight();
            RectF bounds = new RectF((W - w) / 2, (H - h) / 2, (W + w) / 2, (H + h) / 2);
            if (theme != null) p.setShadowLayer(4f, 0f, 2.5f, 0x32222a51);
            c.drawBitmap(result.icon, null, bounds, p);
            p.clearShadowLayer();
        } else if (banner == null) {
            p.setColor(Color.WHITE);
            p.setTextSize(62);
            p.setTextAlign(Paint.Align.CENTER);
            c.drawText(
                    item.name.length() > 0 ? item.name.substring(0, 1) : "?", W / 2, H / 2 + 22, p);
        }
        p.setShader(
                new LinearGradient(
                        0,
                        0,
                        0,
                        H,
                        new int[] {0x30ffffff, 0x00ffffff, 0x00000000, 0x10010a22},
                        new float[] {0, .27f, .76f, 1},
                        Shader.TileMode.CLAMP));
        c.drawRoundRect(r, radius, radius, p);
        p.setStyle(Paint.Style.STROKE);
        p.setStrokeWidth(2.2f);
        p.setShader(
                new LinearGradient(
                        0,
                        0,
                        0,
                        H,
                        new int[] {0xaaffffff, 0x20ffffff, 0x12ffffff, 0x40ffffff},
                        new float[] {0, .17f, .86f, 1},
                        Shader.TileMode.CLAMP));
        c.drawRoundRect(r, radius, radius, p);
        result.art = bm;
        if (banner != null) banner.recycle();
        return result;
    }
}
