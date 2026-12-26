package br.com.miguel.liquidtv;

import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.graphics.Path;
import android.graphics.RectF;
import android.view.View;

/** Hand-drawn line/fill icons (SF Symbols flavour) rendered on Canvas. */
public class IconView extends View {
    public static final int WIFI = 1;
    public static final int BLUETOOTH = 2;
    public static final int IMAGE = 3;
    public static final int SPEAKER = 4;
    public static final int GRID = 5;
    public static final int PERSON = 6;
    public static final int MOON = 7;
    public static final int INFO = 8;
    public static final int SUN = 9;
    public static final int PLAY = 10;
    public static final int PAUSE = 11;
    public static final int NEXT = 12;
    public static final int PREV = 13;
    public static final int SHUFFLE = 14;
    public static final int REPEAT = 15;
    public static final int VOLUME = 16;
    public static final int GEAR = 17;
    public static final int BACK = 18;
    public static final int HOME = 19;
    public static final int PLUS = 20;
    public static final int CHECK = 21;
    public static final int MENU = 22;
    public static final int EXPAND = 23;
    public static final int CHEVRON_R = 24;
    public static final int MINUS = 25;

    private int type;
    private int iconColor = 0xFFFFFFFF;
    private final Paint stroke = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint fill = new Paint(Paint.ANTI_ALIAS_FLAG);

    public IconView(Context ctx, int type) {
        super(ctx);
        this.type = type;
        stroke.setStyle(Paint.Style.STROKE);
        stroke.setStrokeCap(Paint.Cap.ROUND);
        stroke.setStrokeJoin(Paint.Join.ROUND);
        fill.setStyle(Paint.Style.FILL);
    }

    public void setType(int t) { type = t; invalidate(); }
    public void setIconColor(int c) { iconColor = c; invalidate(); }
    public int getIconColor() { return iconColor; }

    @Override protected void onDraw(Canvas c) {
        float w = getWidth(), h = getHeight();
        if (w <= 0 || h <= 0) return;
        float s = Math.min(w, h);
        float cx = w / 2f, cy = h / 2f;
        float u = s / 100f; // unit: icon designed on 100x100 box
        stroke.setColor(iconColor);
        fill.setColor(iconColor);
        stroke.setStrokeWidth(8f * u);
        // inset by 14 units so strokes don't clip
        float x0 = cx - 36f * u, y0 = cy - 36f * u, x1 = cx + 36f * u, y1 = cy + 36f * u;
        float bw = x1 - x0, bh = y1 - y0;

        switch (type) {
            case WIFI: {
                float px = cx, py = y0 + bh * 0.78f;
                float[] radii = {0.30f, 0.52f, 0.74f};
                for (float rf : radii) {
                    float r = bw * rf * 0.62f;
                    RectF rect = new RectF(px - r, py - r, px + r, py + r);
                    c.drawArc(rect, 215f, 130f, false, stroke);
                }
                c.drawCircle(px, py, 5.5f * u, fill);
                break;
            }
            case BLUETOOTH: {
                Path p = new Path();
                p.moveTo(cx - 14f * u, y0);
                p.lineTo(cx + 24f * u, y0 + bh * 0.30f);
                p.lineTo(cx + 0f * u, cy);
                p.lineTo(cx + 24f * u, y0 + bh * 0.70f);
                p.lineTo(cx - 14f * u, y1);
                p.close();
                c.drawPath(p, stroke);
                c.drawLine(cx - 14f * u, cy, cx + 24f * u, y0 + bh * 0.30f, stroke);
                break;
            }
            case IMAGE: {
                float r = 10f * u;
                RectF rect = new RectF(x0, y0, x1, y1);
                c.drawRoundRect(rect, r, r, stroke);
                c.drawCircle(x0 + bw * 0.30f, y0 + bh * 0.30f, 6f * u, fill);
                Path m = new Path();
                m.moveTo(x0 + 6f * u, y1 - 8f * u);
                m.lineTo(x0 + bw * 0.38f, y0 + bh * 0.52f);
                m.lineTo(x0 + bw * 0.58f, y0 + bh * 0.70f);
                m.lineTo(x0 + bw * 0.72f, y0 + bh * 0.56f);
                m.lineTo(x1 - 6f * u, y1 - 8f * u);
                c.drawPath(m, stroke);
                break;
            }
            case SPEAKER:
            case VOLUME: {
                Path p = new Path();
                float sx = x0 + 4f * u;
                p.moveTo(sx, cy - 10f * u);
                p.lineTo(sx + 16f * u, cy - 10f * u);
                p.lineTo(x0 + bw * 0.52f, y0 + 8f * u);
                p.lineTo(x0 + bw * 0.52f, y1 - 8f * u);
                p.lineTo(sx + 16f * u, cy + 10f * u);
                p.close();
                c.drawPath(p, fill);
                float px = x0 + bw * 0.52f;
                float[] radii = {0.20f, 0.36f};
                for (float rf : radii) {
                    float r = bw * rf;
                    RectF rect = new RectF(px - r, cy - r, px + r, cy + r);
                    c.drawArc(rect, -55f, 110f, false, stroke);
                }
                break;
            }
            case GRID: {
                float gap = 10f * u, cell = (bw - gap) / 2f, r = 8f * u;
                for (int i = 0; i < 2; i++) for (int j = 0; j < 2; j++) {
                    RectF rect = new RectF(x0 + i * (cell + gap), y0 + j * (cell + gap),
                            x0 + i * (cell + gap) + cell, y0 + j * (cell + gap) + cell);
                    c.drawRoundRect(rect, r, r, fill);
                }
                break;
            }
            case PERSON: {
                c.drawCircle(cx, y0 + bh * 0.32f, 13f * u, stroke);
                RectF rect = new RectF(cx - bw * 0.34f, y0 + bh * 0.44f,
                        cx + bw * 0.34f, y0 + bh * 1.02f);
                c.drawArc(rect, 180f, 180f, false, stroke);
                break;
            }
            case MOON: {
                Path p = new Path();
                float r = bw * 0.42f;
                RectF rect = new RectF(cx - r, cy - r, cx + r, cy + r);
                p.addArc(rect, 115f, 250f);
                RectF rect2 = new RectF(cx - r * 0.35f, cy - r * 0.92f,
                        cx + r * 1.25f, cy + r * 0.68f);
                // crescent via even-odd fill of two circles
                Path cres = new Path();
                cres.addCircle(cx - r * 0.12f, cy, r, Path.Direction.CW);
                Path cut = new Path();
                cut.addCircle(cx + r * 0.34f, cy - r * 0.18f, r * 0.82f, Path.Direction.CW);
                cres.op(cut, Path.Op.DIFFERENCE);
                c.drawPath(cres, fill);
                // sparkle star
                float sx = cx + r * 0.62f, sy = cy - r * 0.55f, sr = 9f * u;
                Path star = new Path();
                star.moveTo(sx, sy - sr);
                star.quadTo(sx, sy, sx + sr, sy);
                star.quadTo(sx, sy, sx, sy + sr);
                star.quadTo(sx, sy, sx - sr, sy);
                star.quadTo(sx, sy, sx, sy - sr);
                c.drawPath(star, fill);
                break;
            }
            case INFO: {
                c.drawCircle(cx, cy, bw * 0.46f, stroke);
                c.drawCircle(cx, y0 + bh * 0.30f, 4.5f * u, fill);
                c.drawLine(cx, y0 + bh * 0.46f, cx, y0 + bh * 0.72f, stroke);
                break;
            }
            case SUN: {
                float r = bw * 0.20f;
                c.drawCircle(cx, cy, r, stroke);
                for (int i = 0; i < 8; i++) {
                    double a = Math.PI / 4 * i + Math.PI / 8;
                    float xA = cx + (float) Math.cos(a) * r * 1.45f;
                    float yA = cy + (float) Math.sin(a) * r * 1.45f;
                    float xB = cx + (float) Math.cos(a) * r * 2.05f;
                    float yB = cy + (float) Math.sin(a) * r * 2.05f;
                    c.drawLine(xA, yA, xB, yB, stroke);
                }
                break;
            }
            case PLAY: {
                Path p = new Path();
                p.moveTo(cx - 22f * u, y0 + 6f * u);
                p.lineTo(cx + 28f * u, cy);
                p.lineTo(cx - 22f * u, y1 - 6f * u);
                p.close();
                c.drawPath(p, fill);
                break;
            }
            case PAUSE: {
                float bw2 = 16f * u, gap = 12f * u, r = 5f * u;
                RectF a = new RectF(cx - gap / 2 - bw2, cy - 26f * u, cx - gap / 2, cy + 26f * u);
                RectF b = new RectF(cx + gap / 2, cy - 26f * u, cx + gap / 2 + bw2, cy + 26f * u);
                c.drawRoundRect(a, r, r, fill);
                c.drawRoundRect(b, r, r, fill);
                break;
            }
            case NEXT: {
                Path p = new Path();
                p.moveTo(cx - 28f * u, y0 + 8f * u);
                p.lineTo(cx + 14f * u, cy);
                p.lineTo(cx - 28f * u, y1 - 8f * u);
                p.close();
                c.drawPath(p, fill);
                float bx = cx + 24f * u;
                c.drawLine(bx, cy - 26f * u, bx, cy + 26f * u, stroke);
                break;
            }
            case PREV: {
                Path p = new Path();
                p.moveTo(cx + 28f * u, y0 + 8f * u);
                p.lineTo(cx - 14f * u, cy);
                p.lineTo(cx + 28f * u, y1 - 8f * u);
                p.close();
                c.drawPath(p, fill);
                float bx = cx - 24f * u;
                c.drawLine(bx, cy - 26f * u, bx, cy + 26f * u, stroke);
                break;
            }
            case SHUFFLE: {
                Path top = new Path();
                top.moveTo(x0 + 2f * u, y0 + bh * 0.30f);
                top.cubicTo(cx - 6f * u, y0 + bh * 0.30f, x0 + bw * 0.62f, y0 + bh * 0.78f,
                        x1 - 16f * u, y0 + bh * 0.74f);
                c.drawPath(top, stroke);
                Path bot = new Path();
                bot.moveTo(x0 + 2f * u, y0 + bh * 0.72f);
                bot.cubicTo(cx - 6f * u, y0 + bh * 0.72f, x0 + bw * 0.62f, y0 + bh * 0.24f,
                        x1 - 16f * u, y0 + bh * 0.28f);
                c.drawPath(bot, stroke);
                // arrowheads
                arrowHead(c, x1 - 16f * u, y0 + bh * 0.74f, 0.5f, u, fill);
                arrowHead(c, x1 - 16f * u, y0 + bh * 0.28f, -0.5f, u, fill);
                break;
            }
            case REPEAT: {
                float r = bw * 0.30f;
                RectF rect = new RectF(cx - r, cy - r, cx + r, cy + r);
                c.drawArc(rect, -30f, 280f, false, stroke);
                float ax = cx + r * 0.72f, ay = cy - r * 0.72f;
                // arrow head at top-right pointing right/down
                Path p = new Path();
                p.moveTo(ax - 4f * u, ay - 14f * u);
                p.lineTo(ax + 16f * u, ay + 2f * u);
                p.lineTo(ax - 4f * u, ay + 16f * u);
                p.close();
                c.drawPath(p, fill);
                break;
            }
            case GEAR: {
                float teeth = 8;
                float rOut = bw * 0.44f;
                Paint thick = new Paint(stroke);
                thick.setStrokeWidth(13f * u);
                for (int i = 0; i < teeth; i++) {
                    double a = Math.PI * 2 * i / teeth;
                    float tx = cx + (float) Math.cos(a) * rOut * 0.82f;
                    float ty = cy + (float) Math.sin(a) * rOut * 0.82f;
                    float tx2 = cx + (float) Math.cos(a) * rOut * 1.08f;
                    float ty2 = cy + (float) Math.sin(a) * rOut * 1.08f;
                    c.drawLine(tx, ty, tx2, ty2, thick);
                }
                c.drawCircle(cx, cy, rOut * 0.78f, stroke);
                c.drawCircle(cx, cy, rOut * 0.34f, fill);
                break;
            }
            case BACK: {
                c.drawLine(cx + 16f * u, y0 + 8f * u, cx - 18f * u, cy, stroke);
                c.drawLine(cx - 18f * u, cy, cx + 16f * u, y1 - 8f * u, stroke);
                break;
            }
            case CHEVRON_R: {
                c.drawLine(cx - 16f * u, y0 + 8f * u, cx + 18f * u, cy, stroke);
                c.drawLine(cx + 18f * u, cy, cx - 16f * u, y1 - 8f * u, stroke);
                break;
            }
            case HOME: {
                Path roof = new Path();
                roof.moveTo(x0 + 2f * u, cy);
                roof.lineTo(cx, y0 + 4f * u);
                roof.lineTo(x1 - 2f * u, cy);
                c.drawPath(roof, stroke);
                float bodyL = x0 + bw * 0.18f, bodyR = x1 - bw * 0.18f;
                c.drawLine(bodyL, cy - 2f * u, bodyL, y1 - 2f * u, stroke);
                c.drawLine(bodyR, cy - 2f * u, bodyR, y1 - 2f * u, stroke);
                c.drawLine(bodyL, y1 - 2f * u, bodyR, y1 - 2f * u, stroke);
                break;
            }
            case PLUS: {
                c.drawCircle(cx, cy, bw * 0.44f, stroke);
                c.drawLine(cx - 16f * u, cy, cx + 16f * u, cy, stroke);
                c.drawLine(cx, cy - 16f * u, cx, cy + 16f * u, stroke);
                break;
            }
            case MINUS: {
                c.drawLine(cx - 20f * u, cy, cx + 20f * u, cy, stroke);
                break;
            }
            case CHECK: {
                c.drawLine(cx - 24f * u, cy + 2f * u, cx - 6f * u, cy + 20f * u, stroke);
                c.drawLine(cx - 6f * u, cy + 20f * u, cx + 26f * u, cy - 20f * u, stroke);
                break;
            }
            case MENU: {
                float my = bh * 0.28f;
                c.drawLine(x0 + 6f * u, y0 + my, x1 - 6f * u, y0 + my, stroke);
                c.drawLine(x0 + 6f * u, cy, x1 - 6f * u, cy, stroke);
                c.drawLine(x0 + 6f * u, y1 - my, x1 - 6f * u, y1 - my, stroke);
                break;
            }
            case EXPAND: {
                float len = 20f * u;
                // four corners
                c.drawLine(x0 + 4f * u, y0 + 4f * u + len, x0 + 4f * u, y0 + 4f * u, stroke);
                c.drawLine(x0 + 4f * u, y0 + 4f * u, x0 + 4f * u + len, y0 + 4f * u, stroke);
                c.drawLine(x1 - 4f * u - len, y0 + 4f * u, x1 - 4f * u, y0 + 4f * u, stroke);
                c.drawLine(x1 - 4f * u, y0 + 4f * u, x1 - 4f * u, y0 + 4f * u + len, stroke);
                c.drawLine(x1 - 4f * u, y1 - 4f * u - len, x1 - 4f * u, y1 - 4f * u, stroke);
                c.drawLine(x1 - 4f * u, y1 - 4f * u, x1 - 4f * u - len, y1 - 4f * u, stroke);
                c.drawLine(x0 + 4f * u + len, y1 - 4f * u, x0 + 4f * u, y1 - 4f * u, stroke);
                c.drawLine(x0 + 4f * u, y1 - 4f * u, x0 + 4f * u, y1 - 4f * u - len, stroke);
                break;
            }
            default:
                c.drawCircle(cx, cy, bw * 0.3f, fill);
                break;
        }
    }

    private void arrowHead(Canvas c, float x, float y, float dir, float u, Paint p) {
        Path path = new Path();
        path.moveTo(x + 14f * u, y);
        path.lineTo(x - 4f * u, y - 11f * u * (dir > 0 ? 1 : -1) * (dir > 0 ? 1 : -1));
        path.lineTo(x - 4f * u, y + 11f * u);
        path.close();
        c.drawPath(path, p);
    }
}
