package br.com.miguel.liquidtv;

import android.content.Context;
import android.util.TypedValue;
import android.view.View;
import android.view.ViewGroup;
import android.widget.FrameLayout;
import android.widget.TextView;

import java.util.ArrayList;
import java.util.List;

/**
 * A screen whose direct children are positioned by fractions of the screen
 * size (resolution independent, matches the 1920x1080 design at any TV).
 * Text sizes are also registered as fractions of width and applied on layout.
 */
public class BaseScreen extends FrameLayout {

    public static class FracParams extends FrameLayout.LayoutParams {
        public float fx, fy, fw, fh;
        public FracParams(float fx, float fy, float fw, float fh) {
            super(LayoutParams.MATCH_PARENT, LayoutParams.MATCH_PARENT);
            this.fx = fx; this.fy = fy; this.fw = fw; this.fh = fh;
        }
    }

    private static class TextReg {
        TextView tv; float frac; float extraPx = 0f;
        TextReg(TextView tv, float frac) { this.tv = tv; this.frac = frac; }
    }

    private final List<TextReg> textRegs = new ArrayList<TextReg>();
    protected MainActivity activity;

    public BaseScreen(Context ctx) {
        super(ctx);
        setLayoutParams(new LayoutParams(LayoutParams.MATCH_PARENT, LayoutParams.MATCH_PARENT));
    }

    public void setActivity(MainActivity a) { activity = a; }

    /** Add child stretched over fractional rect (fractions of screen w/h). */
    public void addAt(View child, float fx, float fy, float fw, float fh) {
        addView(child, new FracParams(fx, fy, fw, fh));
    }

    /** Register a TextView whose size = frac * screenWidth (in px). */
    public void regText(TextView tv, float fracOfWidth) {
        textRegs.add(new TextReg(tv, fracOfWidth));
        applyTextRegs();
    }

    protected void applyTextRegs() {
        int w = getWidth();
        if (w <= 0) return;
        for (TextReg r : textRegs) {
            r.tv.setTextSize(TypedValue.COMPLEX_UNIT_PX, w * r.frac + r.extraPx);
        }
    }

    @Override protected void onMeasure(int widthMeasureSpec, int heightMeasureSpec) {
        super.onMeasure(widthMeasureSpec, heightMeasureSpec);
        int w = MeasureSpec.getSize(widthMeasureSpec);
        int h = MeasureSpec.getSize(heightMeasureSpec);
        for (int i = 0; i < getChildCount(); i++) {
            View child = getChildAt(i);
            ViewGroup.LayoutParams lp = child.getLayoutParams();
            if (lp instanceof FracParams) {
                FracParams fp = (FracParams) lp;
                int cw = MeasureSpec.makeMeasureSpec(Math.max(1, Math.round(w * fp.fw)), MeasureSpec.EXACTLY);
                int ch = MeasureSpec.makeMeasureSpec(Math.max(1, Math.round(h * fp.fh)), MeasureSpec.EXACTLY);
                child.measure(cw, ch);
            }
        }
    }

    @Override protected void onLayout(boolean changed, int l, int t, int r, int b) {
        int w = r - l, h = b - t;
        for (int i = 0; i < getChildCount(); i++) {
            View child = getChildAt(i);
            ViewGroup.LayoutParams lp = child.getLayoutParams();
            if (lp instanceof FracParams) {
                FracParams fp = (FracParams) lp;
                int cl = Math.round(w * fp.fx);
                int ct = Math.round(h * fp.fy);
                int cr = cl + child.getMeasuredWidth();
                int cb = ct + child.getMeasuredHeight();
                child.layout(cl, ct, cr, cb);
            }
        }
        if (changed) {
            applyTextRegs();
            onScreenSized(w, h);
        }
    }

    /** Hook: called every time the screen gets (re)sized. */
    protected void onScreenSized(int w, int h) {}

    /** Called when this screen becomes visible; used for entrance animations + focus. */
    public void onShow() {}

    // ---------- common builders ----------
    public TextView text(String s, int color, float fracSize, boolean bold) {
        TextView tv = new TextView(getContext());
        tv.setText(s);
        tv.setTextColor(color);
        if (bold) tv.setTypeface(android.graphics.Typeface.create("sans-serif-medium",
                android.graphics.Typeface.BOLD));
        else tv.setTypeface(android.graphics.Typeface.create("sans-serif", android.graphics.Typeface.NORMAL));
        tv.setIncludeFontPadding(false);
        regText(tv, fracSize);
        return tv;
    }

    public IconView icon(int type, float sizeDp) {
        IconView iv = new IconView(getContext(), type);
        int px = Math.round(Fx.dp(getContext(), sizeDp));
        iv.setLayoutParams(new LayoutParams(px, px));
        return iv;
    }

    /** Circular glass button hosting an icon. Returns the button (focusable). */
    public android.widget.FrameLayout roundButton(int iconType, float sizeDp, float iconDp, int iconColor) {
        android.widget.FrameLayout btn = new android.widget.FrameLayout(getContext());
        int px = Math.round(Fx.dp(getContext(), sizeDp));
        btn.setLayoutParams(new LayoutParams(px, px));
        btn.setBackground(Fx.glassFor(btn, sizeDp / 2f));
        btn.setFocusable(true);
        IconView iv = new IconView(getContext(), iconType);
        iv.setIconColor(iconColor);
        int ipx = Math.round(Fx.dp(getContext(), iconDp));
        FrameLayout.LayoutParams ilp = new FrameLayout.LayoutParams(ipx, ipx);
        ilp.gravity = android.view.Gravity.CENTER;
        iv.setLayoutParams(ilp);
        btn.addView(iv);
        Fx.focusFx(btn, 1.12f);
        return btn;
    }
}
