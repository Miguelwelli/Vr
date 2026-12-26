package br.lume.tv;

import android.content.Context;
import android.graphics.*;
import android.view.View;

// Uma única pílula sobre o Canvas e a WebView. Não repinta a tela no intervalo estático.
final class VolumePill extends View {
    private final Paint p = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Shader fill = new LinearGradient(0, 36, 0, 80, 0xe3465973,
            0xde263951, Shader.TileMode.CLAMP);
    private final Runnable disappear = () -> animate().alpha(0).translationY(-getHeight() * .02f)
            .setDuration(210).withEndAction(() -> setVisibility(INVISIBLE)).start();
    private float level;

    VolumePill(Context context) {
        super(context);
        setVisibility(INVISIBLE);
        p.setTypeface(Typeface.create("sans-serif-medium", Typeface.NORMAL));
        p.setTextAlign(Paint.Align.CENTER);
    }

    void showLevel(float value) {
        level = value;
        removeCallbacks(disappear);
        animate().cancel();
        if (getVisibility() != VISIBLE) {
            setAlpha(0);
            setTranslationY(-getHeight() * .025f);
            setVisibility(VISIBLE);
        }
        animate().alpha(1).translationY(0).setDuration(155).start();
        invalidate();
        postDelayed(disappear, 1550);
    }

    @Override protected void onDetachedFromWindow() {
        removeCallbacks(disappear);
        animate().cancel();
        super.onDetachedFromWindow();
    }

    @Override protected void onDraw(Canvas c) {
        float s = Math.min(getWidth() / 1280f, getHeight() / 720f);
        c.translate(getWidth() / 2f, 0);
        c.scale(s, s);
        p.setStyle(Paint.Style.FILL);
        p.setColor(Color.WHITE);
        p.setShader(fill);
        c.drawRoundRect(-120, 36, 120, 80, 22, 22, p);
        p.setShader(null);
        p.setStyle(Paint.Style.STROKE);
        p.setColor(0x8cffffff);
        p.setStrokeWidth(1.3f);
        c.drawRoundRect(-120, 36, 120, 80, 22, 22, p);
        p.setStyle(Paint.Style.FILL);
        p.setTextSize(17);
        p.setColor(Color.WHITE);
        c.drawText(level == 0 ? "Mudo" : "Volume", -64, 64, p);
        p.setColor(0x55ffffff);
        c.drawRoundRect(-14, 55, 96, 61, 3, 3, p);
        p.setColor(Color.WHITE);
        if (level > 0) c.drawRoundRect(-14, 55, -14 + 110 * level, 61, 3, 3, p);
    }
}
