package br.lume.tv;

import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.RectF;

/**
 * Ícones vetoriais desenhados no Canvas.
 *
 * <p>Nada aqui depende de emoji, de fonte de ícones ou de glifo do sistema: em TV Box antiga o
 * desenho é o mesmo do aparelho novo. Cada rotina deixa o Paint no estado FILL para quem chama.
 */
final class Icons {
    private Icons() {}

    private static final RectF BOX = new RectF();
    private static final android.graphics.Path PATH = new android.graphics.Path();

    private static void stroke(Paint p, int color, float width) {
        p.setShader(null);
        p.setColor(color);
        p.setAlpha(255);
        p.setStyle(Paint.Style.STROKE);
        p.setStrokeWidth(width);
        p.setStrokeCap(Paint.Cap.ROUND);
        p.setStrokeJoin(Paint.Join.ROUND);
    }

    private static void fill(Paint p, int color) {
        p.setShader(null);
        p.setColor(color);
        p.setAlpha(255);
        p.setStyle(Paint.Style.FILL);
    }

    private static void done(Paint p) {
        p.setStyle(Paint.Style.FILL);
        p.setStrokeCap(Paint.Cap.ROUND);
        p.setStrokeJoin(Paint.Join.ROUND);
    }

    /** Sacola de compras — botão Store. */
    static void bag(Canvas c, Paint p, float x, float y, float s, int color) {
        float w = s * .78f, h = s * .70f;
        stroke(p, color, Math.max(1.4f, s * .095f));
        BOX.set(x - w / 2, y - h / 2 + s * .12f, x + w / 2, y + h / 2 + s * .12f);
        c.drawRoundRect(BOX, s * .16f, s * .16f, p);
        BOX.set(x - w * .26f, y - h / 2 - s * .02f, x + w * .26f, y + s * .02f);
        c.drawArc(BOX, 180f, 180f, false, p);
        done(p);
    }

    /** Quatro quadrantes — botão Apps. */
    static void apps(Canvas c, Paint p, float x, float y, float s, int color) {
        fill(p, color);
        float g = s * .10f, q = (s - g) / 2f, r = s * .10f;
        for (int i = 0; i < 4; i++) {
            float bx = x - s / 2 + (i % 2) * (q + g);
            float by = y - s / 2 + (i / 2) * (q + g);
            c.drawRoundRect(bx, by, bx + q, by + q, r, r, p);
        }
        done(p);
    }

    /** Engrenagem — botão Configurações. */
    static void gear(Canvas c, Paint p, float x, float y, float s, int color) {
        float outer = s * .40f, inner = s * .155f;
        stroke(p, color, Math.max(1.5f, s * .10f));
        c.drawCircle(x, y, outer, p);
        float tooth = s * .36f, half = s * .055f;
        for (int i = 0; i < 8; i++) {
            double a = i * Math.PI / 4.0;
            float cos = (float) Math.cos(a), sin = (float) Math.sin(a);
            c.drawLine(x + cos * (outer + s * .06f), y + sin * (outer + s * .06f),
                    x + cos * (outer + tooth), y + sin * (outer + tooth), p);
            c.drawLine(x + cos * (outer + tooth) - sin * half, y + sin * (outer + tooth) + cos * half,
                    x + cos * (outer + tooth) + sin * half, y + sin * (outer + tooth) - cos * half, p);
        }
        fill(p, color);
        c.drawCircle(x, y, inner, p);
        done(p);
    }

    /** Sinal de Wi-Fi. strength 0 = sem rede. */
    static void wifi(Canvas c, Paint p, float x, float y, float s, int color, float strength) {
        stroke(p, color, Math.max(1.6f, s * .105f));
        float base = y + s * .30f;
        for (int i = 0; i < 3; i++) {
            float r = s * (.30f + .22f * i);
            BOX.set(x - r, base - r, x + r, base + r);
            c.drawArc(BOX, 225f, 90f, false, p);
        }
        fill(p, color);
        c.drawCircle(x, base - s * .04f, Math.max(1.6f, s * .075f), p);
        if (strength < .99f) {
            // Sem rede: um corte diagonal discreto por cima do sinal.
            stroke(p, color, Math.max(1.4f, s * .075f));
            c.drawLine(x - s * .34f, y - s * .30f, x + s * .34f, y + s * .30f, p);
        }
        done(p);
    }

    /** Armazenamento: unidade com nível de ocupação. */
    static void storage(Canvas c, Paint p, float x, float y, float s, float used, int color) {
        float w = s * .90f, h = s * .62f;
        stroke(p, color, Math.max(1.5f, s * .095f));
        BOX.set(x - w / 2, y - h / 2, x + w / 2, y + h / 2 + s * .04f);
        c.drawRoundRect(BOX, s * .12f, s * .12f, p);
        float inside = Math.max(0f, Math.min(1f, used));
        if (inside > .01f) {
            fill(p, color);
            float bar = (w - s * .26f) * inside;
            float by = y + h / 2 + s * .04f - s * .20f;
            c.drawRoundRect(x - w / 2 + s * .13f, by, x - w / 2 + s * .13f + bar,
                    by + s * .11f, s * .055f, s * .055f, p);
        }
        fill(p, color);
        c.drawCircle(x + w / 2 - s * .16f, y - h / 2 + s * .14f, Math.max(1.2f, s * .05f), p);
        done(p);
    }

    /** Alto-falante — pílula "Ouvir". */
    static void speaker(Canvas c, Paint p, float x, float y, float s, int color) {
        fill(p, color);
        BOX.set(x - s * .34f, y - s * .17f, x - s * .06f, y + s * .17f);
        c.drawRoundRect(BOX, s * .05f, s * .05f, p);
        PATH.rewind();
        android.graphics.Path cone = PATH;
        cone.moveTo(x - s * .10f, y - s * .14f);
        cone.lineTo(x + s * .12f, y - s * .40f);
        cone.lineTo(x + s * .12f, y + s * .40f);
        cone.lineTo(x - s * .10f, y + s * .14f);
        cone.close();
        c.drawPath(cone, p);
        stroke(p, color, Math.max(1.4f, s * .085f));
        BOX.set(x - s * .02f, y - s * .26f, x + s * .40f, y + s * .26f);
        c.drawArc(BOX, -55f, 110f, false, p);
        BOX.set(x - s * .02f, y - s * .42f, x + s * .62f, y + s * .42f);
        c.drawArc(BOX, -48f, 96f, false, p);
        done(p);
    }

    /** Triângulo apontando para o lado (play, anterior, próxima). */
    static void triangle(Canvas c, Paint p, float x, float y, float size, int color, boolean left) {
        fill(p, color);
        float dir = left ? -1f : 1f;
        PATH.rewind();
        android.graphics.Path t = PATH;
        t.moveTo(x - dir * size * .55f, y - size);
        t.lineTo(x + dir * size * .75f, y);
        t.lineTo(x - dir * size * .55f, y + size);
        t.close();
        c.drawPath(t, p);
        done(p);
    }

    static void bar(Canvas c, Paint p, float x, float y, float w, float h, float r, int color) {
        fill(p, color);
        c.drawRoundRect(x, y, x + w, y + h, r, r, p);
        done(p);
    }

    /** Nota musical — selo de música na capa. */
    static void note(Canvas c, Paint p, float x, float y, float s, int color) {
        fill(p, color);
        c.drawCircle(x - s * .22f, y + s * .26f, s * .19f, p);
        stroke(p, color, Math.max(1.4f, s * .12f));
        c.drawLine(x - s * .04f, y + s * .26f, x - s * .04f, y - s * .34f, p);
        PATH.rewind();
        android.graphics.Path flag = PATH;
        flag.moveTo(x - s * .04f, y - s * .34f);
        flag.quadTo(x + s * .26f, y - s * .24f, x + s * .22f, y - s * .02f);
        c.drawPath(flag, p);
        done(p);
    }

    /** Seta para baixo — indicador de rolagem. */
    static void chevron(Canvas c, Paint p, float x, float y, float s, int color, float angle) {
        c.save();
        c.rotate(angle, x, y);
        stroke(p, color, Math.max(1.6f, s * .18f));
        c.drawLine(x - s * .34f, y - s * .12f, x, y + s * .22f, p);
        c.drawLine(x, y + s * .22f, x + s * .34f, y - s * .12f, p);
        c.restore();
        done(p);
    }

    /** Marca de seleção (usada nos menus). */
    static void check(Canvas c, Paint p, float x, float y, float s, int color) {
        stroke(p, color, Math.max(1.8f, s * .22f));
        c.drawLine(x - s * .34f, y, x - s * .08f, y + s * .28f, p);
        c.drawLine(x - s * .08f, y + s * .28f, x + s * .38f, y - s * .30f, p);
        done(p);
    }
}
