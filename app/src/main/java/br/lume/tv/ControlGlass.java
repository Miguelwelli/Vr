package br.lume.tv;

import android.graphics.*;
import android.graphics.drawable.Drawable;

// All effects use the launcher's Canvas. No window overlay, screenshot permission or GPU blur.
final class ControlGlass implements ControlDeck.Surface {
    private static final int[] ICONS = {
        R.drawable.cc_home, R.drawable.cc_tab, R.drawable.cc_user, R.drawable.cc_power,
        R.drawable.cc_wifi, R.drawable.cc_lan, R.drawable.cc_moon, R.drawable.cc_audio,
        R.drawable.cc_timer, R.drawable.cc_pad, R.drawable.cc_access, R.drawable.cc_family,
        R.drawable.cc_search, R.drawable.cc_check, R.drawable.cc_back, R.drawable.cc_speaker
    };
    private final Drawable[] icons = new Drawable[ICONS.length];
    private final Launcher v;
    private final Shader fill = Glass.vertical(
            new int[] {0x49f2f8ff, 0x28c6e1ff, 0x13aacfff, 0x2abce7ff},
            new float[] {0, .18f, .75f, 1});
    private final Shader rim = Glass.vertical(
            new int[] {0x9cffffff, 0x38e2f0ff, 0x19e6f4ff, 0x50d8eeff},
            new float[] {0, .22f, .68f, 1});
    private final Shader shade = new LinearGradient(430, 0, 1280, 0,
            0x0003071b, 0x62040922, Shader.TileMode.CLAMP);
    private Bitmap frost;
    boolean capture;
    private boolean detailed;

    ControlGlass(Launcher owner) { v = owner; }

    // Only the launcher grid is sampled. Scale it to 128 x 72 before softening the colors.
    private void snapshot() {
        capture = false;
        frost = null;
        if (!detailed || v.scroll < 15 || v.art.fog[v.theme] == null) return;
        Bitmap sample = Bitmap.createBitmap(128, 72, Bitmap.Config.RGB_565);
        Canvas screen = v.c;
        try {
            v.c = new Canvas(sample);
            v.c.scale(.1f, .1f);
            v.bitmap(v.art.fog[v.theme], 0, 0, 1280, 720, 1);
            v.drawCards(1, 1, 1, 1);
        } finally {
            v.c = screen;
        }
        int[] src = new int[128 * 72], dst = new int[src.length];
        sample.getPixels(src, 0, 128, 0, 0, 128, 72);
        for (int pass = 0; pass < 4; pass++) {
            boolean horizontal = (pass & 1) == 0;
            for (int y = 0; y < 72; y++) {
                for (int x = 0; x < 128; x++) {
                    int r = 0, g = 0, b = 0;
                    for (int k = -2; k <= 2; k++) {
                        int index = horizontal ? y * 128 + Math.max(0, Math.min(127, x + k))
                                : Math.max(0, Math.min(71, y + k)) * 128 + x;
                        int color = src[index];
                        r += Color.red(color);
                        g += Color.green(color);
                        b += Color.blue(color);
                    }
                    dst[y * 128 + x] = Color.rgb(r / 5, g / 5, b / 5);
                }
            }
            int[] tmp = src;
            src = dst;
            dst = tmp;
        }
        sample.setPixels(src, 0, 128, 0, 0, 128, 72);
        frost = sample;
    }

    void draw(ControlDeck deck, float amount, float focus, float press, float toggle, float page) {
        detailed = !v.lite;
        if (capture && v.mode == Launcher.CONTROLS) snapshot();
        v.c.drawColor(Glass.fade(0x2a030b27, amount));
        v.overlay(shade, amount);
        float a = amount * (.65f + .35f * page);
        if (a < .999f && detailed) v.c.saveLayerAlpha(745, 0, 1280, 618, Math.round(a * 255));
        else v.c.save();
        float size = detailed ? .79f + .21f * amount : 1;
        v.c.translate((detailed ? 14 : 465) * (1 - amount), -12 * (1 - amount) + 6 * (1 - page));
        v.c.scale(size, size, 1180, 46);
        deck.draw(this, focus, press, toggle);
        v.c.restore();
    }

    @Override public void begin(float x, float y, float scale) {
        v.c.save();
        v.c.scale(scale, scale, x, y);
    }

    @Override public void end() { v.c.restore(); }

    @Override public void fill(float x, float y, float w, float h, float r, int color) {
        v.round(x, y, w, h, r, color);
    }

    @Override public void text(String s, float x, float y, float size, int color, int align, float max) {
        v.label(s, x, y, size, size < 17 ? v.normal : v.medium, color, align, max);
    }

    @Override public void glyph(int id, float x, float y, float size, int color) {
        Drawable d = icons[id];
        if (d == null) {
            d = v.getResources().getDrawable(ICONS[id], null).mutate();
            icons[id] = d;
        }
        d.setBounds(0, 0, (int) size, (int) size);
        d.setTint(color);
        v.c.save();
        v.c.translate(x - size / 2, y - size / 2);
        d.draw(v.c);
        v.c.restore();
    }

    @Override public void plate(float x, float y, float w, float h, float r, float focus) {
        if (detailed) {
            v.bloom(x + w * .5f, y + h * .71f, w * 1.58f, h * 1.51f, 0xff01071b, .39f);
            v.c.save();
            v.mask(x, y, w, h, r);
            Bitmap layer = frost != null ? frost : v.art.fog[v.theme];
            // Magnify about this control's center, independently of its neighbors.
            v.bitmap(layer, -.055f * (x + w / 2), -.055f * (y + h / 2), 1350.4f, 759.6f, .88f);
            v.c.restore();
        }
        v.round(x, y, w, h, r, detailed ? 0x66081333 : 0xe41a2d57);
        v.shader(fill, x, y, w, h, r, false, 1);
        if (focus > 0) v.round(x, y, w, h, r, Glass.fade(0xfffafcff, focus));
        v.shader(rim, x, y, w, h, r, true, 1);
        if (detailed) {
            v.bloom(x + w * .45f, y + 1.1f, w * .48f, 5, 0xfff5fcff, .34f);
            v.bloom(x + 2, y + r, 6, 1.1f * r, 0xffd8efff, .21f);
        }
    }
}
