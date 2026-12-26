package br.lume.tv;

import android.content.Context;
import android.graphics.*;
import android.text.TextPaint;
import android.text.TextUtils;
import android.view.View;

/**
 * Base de desenho do Lume TV.
 *
 * <p>Todas as telas do launcher são pintadas no mesmo Canvas, numa base de 1280 × 720 escalada de
 * forma uniforme. Isso mantém o desenho idêntico em 720p, 1080p e 4K e evita depender de blur de
 * GPU ou de permissão de captura de tela.
 */
abstract class Glass extends View {
    static final int WHITE = 0xffffffff, SOFT = 0xddecf4ff;

    // ---- Paleta "Azul Lume" -------------------------------------------------
    /**
     * Texto principal. Branco puro: sobre o véu do rodapé a pior combinação fica em 5,1:1,
     * e sobre o gradiente no topo, em 8:1 ou mais.
     */
    static final int INK = 0xffffffff;
    /** Texto secundário (18 px ou mais) sobre o gradiente e sobre vidro. */
    static final int INK_SOFT = 0xffe8f2ff;
    /** Rótulos de seção em caixa alta: 14 px, por isso quase branco. */
    static final int INK_LABEL = 0xfff2f8ff;
    /** Tinta escura sobre pílula branca. */
    static final int INK_DARK = 0xff0d2a63;
    /** Vermelho de progresso dos cards de vídeo. */
    static final int RED = 0xffff3b30;
    /** Início e fim do gradiente de fundo. */
    static final int SKY_TOP = 0xff0a4fe0, SKY_BOTTOM = 0xff2e9bff;

    final Paint paint =
            new Paint(Paint.ANTI_ALIAS_FLAG | Paint.FILTER_BITMAP_FLAG | Paint.DITHER_FLAG);
    final TextPaint type = new TextPaint(Paint.ANTI_ALIAS_FLAG | Paint.SUBPIXEL_TEXT_FLAG);
    final Typeface normal = Typeface.create("sans-serif", Typeface.NORMAL);
    final Typeface medium = Typeface.create("sans-serif-medium", Typeface.NORMAL);
    final Typeface strong = Typeface.create("sans-serif", Typeface.BOLD);
    final Typeface thin = Typeface.create("sans-serif-light", Typeface.NORMAL);
    final RectF box = new RectF();
    final Path path = new Path();
    final Matrix mapping = new Matrix();
    final Bitmap glow = Bitmap.createBitmap(128, 128, Bitmap.Config.ARGB_8888);
    final Bitmap shadow = Bitmap.createBitmap(196, 138, Bitmap.Config.ARGB_8888);

    final Shader glassFill =
            vertical(
                    new int[] {0x56ffffff, 0x33def0ff, 0x24cce2ff, 0x3ce4f3ff},
                    new float[] {0, .15f, .69f, 1});
    final Shader darkFill =
            vertical(new int[] {0xe0384c7d, 0xe41d315a, 0xe81e284e}, new float[] {0, .5f, 1});
    final Shader glassRim =
            vertical(
                    new int[] {0xdaf7ffff, 0x44ffffff, 0x25ffffff, 0x69f0faff},
                    new float[] {0, .14f, .83f, 1});

    // ---- Fundo do launcher ---------------------------------------------------
    /** Gradiente vertical #0A4FE0 → #2E9BFF, inclinado como na referência. */
    final Shader sky =
            new LinearGradient(
                    40,
                    -60,
                    260,
                    780,
                    new int[] {SKY_TOP, 0xff1557e6, 0xff2078f2, SKY_BOTTOM},
                    new float[] {0, .30f, .62f, 1},
                    Shader.TileMode.CLAMP);
    /** Brilho azul-claro no canto inferior direito. */
    final Shader skyGlow =
            new RadialGradient(
                    1180,
                    690,
                    720,
                    new int[] {0x6622b8ff, 0x1a1a8cff, 0x00134fd0},
                    new float[] {0, .55f, 1},
                    Shader.TileMode.CLAMP);
    /**
     * Escurecimento no topo: o relógio e as pílulas ficam sobre #0A4FE0 com véu.
     * Branco sobre essa faixa passa de 8:1.
     */
    final Shader skyTop =
            new LinearGradient(
                    0, 0, 0, 208, new int[] {0x66001a52, 0x1f001a52, 0x00001a52},
                    new float[] {0, .60f, 1}, Shader.TileMode.CLAMP);
    /**
     * Véu do rodapé. Sem ele, branco sobre o fim claro do gradiente (#2E9BFF) fica em 2,9:1.
     * Com o véu, a pior combinação de texto pequeno (14 px branco sobre o azul mais claro com
     * 35% de véu) sobe para 5,1:1. Ver docs/DESIGN.md.
     */
    final Shader skyBottom =
            new LinearGradient(
                    0, 336, 0, 720,
                    new int[] {0x0000183f, 0x5900183f, 0x7300183f, 0x8000183f},
                    new float[] {0, .22f, .55f, 1}, Shader.TileMode.CLAMP);

    /** Painel de vidro do rodapé (mais claro que o vidro dos controles). */
    final Shader panelFill =
            vertical(
                    new int[] {0x3dffffff, 0x24d9ecff, 0x14c7e3ff, 0x2e9fd2ff},
                    new float[] {0, .22f, .74f, 1});
    final Shader panelRim =
            vertical(
                    new int[] {0xa6ffffff, 0x33ffffff, 0x1affffff, 0x59d8f1ff},
                    new float[] {0, .18f, .80f, 1});

    final android.util.SparseArray<PorterDuffColorFilter> filters =
            new android.util.SparseArray<>();
    Canvas c;

    Glass(Context ctx) {
        super(ctx);
        Canvas layer = new Canvas(glow);
        paint.setShader(
                new RadialGradient(
                        64,
                        64,
                        64,
                        new int[] {WHITE, 0x80ffffff, 0x1affffff, 0x00ffffff},
                        new float[] {0, .35f, .75f, 1},
                        Shader.TileMode.CLAMP));
        layer.drawRect(0, 0, 128, 128, paint);
        paint.setShader(null);
        paint.setColor(0xff020822);
        paint.setMaskFilter(new BlurMaskFilter(11, BlurMaskFilter.Blur.NORMAL));
        layer = new Canvas(shadow);
        layer.drawRoundRect(31, 28, 165, 110, 13, 13, paint);
        paint.setMaskFilter(null);
        paint.setStrokeCap(Paint.Cap.ROUND);
        paint.setStrokeJoin(Paint.Join.ROUND);
    }

    static Shader vertical(int[] colors, float[] stops) {
        return new LinearGradient(0, 0, 0, 1, colors, stops, Shader.TileMode.CLAMP);
    }

    static float clip(float t) {
        return Math.max(0, Math.min(t, 1));
    }

    static int fade(int argb, float f) {
        return (argb & 0xffffff) | (Math.round((argb >>> 24) * clip(f)) << 24);
    }

    void color(int argb) {
        paint.setStyle(Paint.Style.FILL);
        paint.setColor(argb);
    }

    void round(float x, float y, float w, float h, float r, int col) {
        color(col);
        c.drawRoundRect(x, y, x + w, y + h, r, r, paint);
    }

    void outline(float x, float y, float w, float h, float r, float stroke, int col) {
        color(col);
        paint.setStrokeWidth(stroke);
        paint.setStyle(Paint.Style.STROKE);
        c.drawRoundRect(x, y, x + w, y + h, r, r, paint);
        paint.setStyle(Paint.Style.FILL);
    }

    void line(float x, float y, float xx, float yy, float weight, int col) {
        color(col);
        paint.setStrokeWidth(weight);
        c.drawLine(x, y, xx, yy, paint);
    }

    void disc(float x, float y, float r, int col) {
        color(col);
        c.drawCircle(x, y, r, paint);
    }

    void label(
            String s, float x, float y, float size, Typeface face, int col, int align, float max) {
        type.setColor(col);
        type.setTextSize(size);
        type.setTypeface(face);
        type.setTextAlign(
                align == 0 ? Paint.Align.CENTER : align < 0 ? Paint.Align.LEFT : Paint.Align.RIGHT);
        if (max > 0 && type.measureText(s) > max)
            s = TextUtils.ellipsize(s, type, max, TextUtils.TruncateAt.END).toString();
        c.drawText(s, x, y - (type.ascent() + type.descent()) * .5f, type);
    }

    void center(String s, float x, float y, float size, int col) {
        label(s, x, y, size, medium, col, 0, 0);
    }

    float measure(String s, float size, Typeface face) {
        type.setTextSize(size);
        type.setTypeface(face);
        return type.measureText(s);
    }

    /**
     * Título de até duas linhas, cortado com reticências no fim da segunda.
     *
     * <p>É o formato do card "Continuar assistindo": o nome do vídeo pode ser longo, e a TV não
     * deve receber um texto que invada o card vizinho.
     */
    void wrap(String s, float x, float y, float size, Typeface face, int col, float max, float lh,
            int lines) {
        if (s == null) s = "";
        type.setColor(col);
        type.setTextSize(size);
        type.setTypeface(face);
        type.setTextAlign(Paint.Align.LEFT);
        String rest = s.trim();
        float baseline = y;
        for (int i = 0; i < lines && rest.length() > 0; i++) {
            int fit = rest.length();
            if (type.measureText(rest) > max) {
                fit = 0;
                while (fit < rest.length() && type.measureText(rest.substring(0, fit + 1)) <= max)
                    fit++;
                if (fit <= 0) fit = 1;
                int space = rest.lastIndexOf(' ', Math.min(fit, rest.length() - 1));
                if (space > 0 && fit < rest.length()) fit = space;
            }
            String part = rest.substring(0, fit).trim();
            boolean last = i == lines - 1 || fit >= rest.length();
            if (last && rest.length() > fit)
                part = TextUtils.ellipsize(rest, type, max, TextUtils.TruncateAt.END).toString();
            c.drawText(part, x, baseline, type);
            rest = rest.substring(Math.min(fit, rest.length())).trim();
            baseline += lh;
        }
    }

    void bitmap(Bitmap b, float x, float y, float w, float h, float alpha) {
        if (b == null || b.isRecycled() || alpha <= 0) return;
        color(fade(WHITE, alpha));
        box.set(x, y, x + w, y + h);
        c.drawBitmap(b, null, box, paint);
    }

    void bloom(float x, float y, float w, float h, int tint, float alpha) {
        if (alpha <= 0) return;
        PorterDuffColorFilter f = filters.get(tint);
        if (f == null) {
            if (filters.size() > 24) filters.clear();
            f = new PorterDuffColorFilter(tint, PorterDuff.Mode.SRC_IN);
            filters.put(tint, f);
        }
        paint.setColorFilter(f);
        bitmap(glow, x - w / 2, y - h / 2, w, h, alpha);
        paint.setColorFilter(null);
    }

    void shader(Shader s, float x, float y, float w, float h, float r, boolean stroke, float a) {
        color(fade(WHITE, a));
        paint.setShader(s);
        mapping.setScale(1, h);
        mapping.postTranslate(0, y);
        s.setLocalMatrix(mapping);
        if (stroke) {
            paint.setStyle(Paint.Style.STROKE);
            paint.setStrokeWidth(1.35f);
        }
        c.drawRoundRect(x, y, x + w, y + h, r, r, paint);
        paint.setShader(null);
        paint.setStyle(Paint.Style.FILL);
    }

    void glass(float x, float y, float w, float h, float r, boolean dark, float a) {
        shader(dark ? darkFill : glassFill, x, y, w, h, r, false, a);
        shader(glassRim, x, y, w, h, r, true, a);
        outline(x + 1.55f, y + 1.6f, w - 3.1f, h - 3.2f, r - 1.2f, 1, fade(0x27ffffff, a));
    }

    /** Vidro do rodapé: um pouco mais denso que o vidro das pílulas. */
    void panel(float x, float y, float w, float h, float r, float a) {
        shader(panelFill, x, y, w, h, r, false, a);
        shader(panelRim, x, y, w, h, r, true, a);
        outline(x + 1.6f, y + 1.7f, w - 3.2f, h - 3.4f, r - 1.3f, 1.1f, fade(0x2effffff, a));
    }

    void mask(float x, float y, float w, float h, float r) {
        path.rewind();
        box.set(x, y, x + w, y + h);
        path.addRoundRect(box, r, r, Path.Direction.CW);
        c.clipPath(path);
    }

    void overlay(Shader s, float a) {
        color(fade(WHITE, a));
        paint.setShader(s);
        c.drawRect(0, 0, 1280, 720, paint);
        paint.setShader(null);
    }

    /** Sombra macia embaixo de um card. Usa a textura desfocada criada no construtor. */
    void dropShadow(float x, float y, float w, float h, float a) {
        bitmap(shadow, x, y, w, h, a);
    }

    /**
     * Fundo do launcher: gradiente azul vivo, brilho no canto e ondas circulares à direita.
     *
     * @param alpha 0 a 1, usado nas transições de tela.
     */
    void background(float alpha) {
        if (alpha <= 0) return;
        color(fade(WHITE, alpha));
        paint.setShader(sky);
        c.drawRect(0, 0, 1280, 720, paint);
        paint.setShader(skyGlow);
        c.drawRect(0, 0, 1280, 720, paint);
        paint.setShader(skyBottom);
        c.drawRect(0, 0, 1280, 720, paint);
        waves(1268, 452, alpha);
        paint.setShader(skyTop);
        c.drawRect(0, 0, 1280, 208, paint);
        paint.setShader(null);
        paint.setStyle(Paint.Style.FILL);
    }

    /** Ondas concêntricas sutis: o "eco" circular da referência, sem imagem de fundo. */
    void waves(float cx, float cy, float alpha) {
        // O shader do fundo ainda está no Paint: sem limpar, as ondas sairiam com ele.
        paint.setShader(null);
        paint.setStyle(Paint.Style.STROKE);
        paint.setStrokeWidth(1.6f);
        for (int i = 0; i < 9; i++) {
            float r = 132 + i * 74;
            int a = Math.round((10.5f - i * .85f) * alpha);
            if (a <= 0) continue;
            paint.setColor((a << 24) | 0x00ffffff);
            c.drawCircle(cx, cy, r, paint);
        }
        paint.setStyle(Paint.Style.FILL);
    }

}
