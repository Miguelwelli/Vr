package br.com.miguel.liquidtv;

import android.animation.Animator;
import android.animation.AnimatorListenerAdapter;
import android.app.Activity;
import android.content.ComponentName;
import android.content.Intent;
import android.content.pm.PackageManager;
import android.content.pm.ResolveInfo;
import android.graphics.Bitmap;
import android.graphics.drawable.Drawable;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.util.DisplayMetrics;
import android.view.KeyEvent;
import android.view.View;
import android.view.ViewGroup;
import android.view.WindowManager;
import android.widget.FrameLayout;
import android.widget.ImageView;
import android.widget.TextView;
import android.widget.Toast;

import java.text.SimpleDateFormat;
import java.util.ArrayList;
import java.util.Collections;
import java.util.Comparator;
import java.util.Date;
import java.util.HashSet;
import java.util.List;
import java.util.Locale;
import java.util.Set;

/**
 * Liquid TV — an Apple-inspired TV launcher with Liquid Glass surfaces,
 * spring physics animations and full D-pad navigation.
 */
public class MainActivity extends Activity {

    public static final String SCREEN_HOME = "home";
    public static final String SCREEN_MUSIC = "music";
    public static final String SCREEN_APPS = "apps";
    public static final String SCREEN_SETTINGS = "settings";

    private static final String[] WALLPAPERS = {"wp_sunset.jpg", "wp_night.jpg"};

    public static class AppEntry {
        public String label;
        public String pkg;
        public String cls;
        public Drawable icon;
    }

    private ImageView wallpaperView;
    private FrameLayout container;
    private HomeScreen homeScreen;
    private MusicScreen musicScreen;
    private AppsScreen appsScreen;
    private SettingsScreen settingsScreen;
    private View currentView;
    private String current = SCREEN_HOME;

    private final List<TextView> clocks = new ArrayList<TextView>();
    private final List<TextView> dates = new ArrayList<TextView>();
    private final Handler handler = new Handler(Looper.getMainLooper());
    private Runnable ticker;

    @Override protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        enterFullscreen();

        FrameLayout root = new FrameLayout(this);
        root.setBackgroundColor(0xFF0B1220);

        wallpaperView = new ImageView(this);
        wallpaperView.setScaleType(ImageView.ScaleType.CENTER_CROP);
        wallpaperView.setLayoutParams(new FrameLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));
        root.addView(wallpaperView);

        container = new FrameLayout(this);
        container.setLayoutParams(new FrameLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));
        root.addView(container);

        homeScreen = new HomeScreen(this);
        homeScreen.setActivity(this);

        musicScreen = new MusicScreen(this);
        musicScreen.setActivity(this);

        appsScreen = new AppsScreen(this);
        appsScreen.setActivity(this);

        settingsScreen = new SettingsScreen(this);
        settingsScreen.setActivity(this);

        addScreen(homeScreen, true);
        addScreen(musicScreen, false);
        addScreen(appsScreen, false);
        addScreen(settingsScreen, false);
        currentView = homeScreen;

        homeScreen.bindActivity(this);
        musicScreen.bindActivity(this);
        appsScreen.bindActivity(this);
        settingsScreen.bindActivity(this);

        setWallpaper(Store.wallpaper(this));

        setContentView(root);

        Player.get().startTicker();
        handler.post(new Runnable() {
            @Override public void run() {
                try { Player.get().attachReal(MainActivity.this); } catch (Throwable ignored) {}
            }
        });

        startClockTicker();
        // initial focus + entrance
        container.post(new Runnable() {
            @Override public void run() {
                homeScreen.onShow();
            }
        });
    }

    private void addScreen(View v, boolean visible) {
        v.setLayoutParams(new FrameLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));
        v.setVisibility(visible ? View.VISIBLE : View.GONE);
        container.addView(v);
    }

    private void enterFullscreen() {
        try {
            getWindow().addFlags(WindowManager.LayoutParams.FLAG_FULLSCREEN);
            getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
            View decor = getWindow().getDecorView();
            decor.setSystemUiVisibility(
                    View.SYSTEM_UI_FLAG_LAYOUT_STABLE
                    | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION
                    | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN
                    | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION
                    | View.SYSTEM_UI_FLAG_FULLSCREEN
                    | View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY);
            if (getActionBar() != null) getActionBar().hide();
        } catch (Throwable ignored) {}
    }

    @Override public void onWindowFocusChanged(boolean hasFocus) {
        super.onWindowFocusChanged(hasFocus);
        if (hasFocus) enterFullscreen();
    }

    // ---------------- navigation ----------------
    public void showScreen(final String name) {
        if (name.equals(current)) return;
        final View incoming;
        if (SCREEN_HOME.equals(name)) incoming = homeScreen;
        else if (SCREEN_MUSIC.equals(name)) incoming = musicScreen;
        else if (SCREEN_APPS.equals(name)) incoming = appsScreen;
        else incoming = settingsScreen;

        final View outgoing = currentView;
        current = name;
        currentView = incoming;

        if (SCREEN_APPS.equals(name)) appsScreen.rebuild(this);

        incoming.setVisibility(View.VISIBLE);
        incoming.setAlpha(0f);
        incoming.setScaleX(0.965f);
        incoming.setScaleY(0.965f);
        incoming.setTranslationY(Fx.dp(incoming, 26f));
        incoming.animate().alpha(1f).scaleX(1f).scaleY(1f).translationY(0f)
                .setDuration(460).setInterpolator(Fx.SPRING_SOFT)
                .setListener(null).start();

        if (outgoing != null && outgoing != incoming) {
            outgoing.animate().alpha(0f).setDuration(170)
                    .setListener(new AnimatorListenerAdapter() {
                        @Override public void onAnimationEnd(Animator a) {
                            outgoing.setVisibility(View.GONE);
                            outgoing.setAlpha(1f);
                        }
                    }).start();
        }

        incoming.post(new Runnable() {
            @Override public void run() {
                if (incoming instanceof BaseScreen) ((BaseScreen) incoming).onShow();
            }
        });
    }

    @Override protected void onNewIntent(Intent intent) {
        super.onNewIntent(intent);
        setIntent(intent);
        showScreen(SCREEN_HOME);
    }

    @Override public boolean onKeyDown(int keyCode, KeyEvent event) {
        if (keyCode == KeyEvent.KEYCODE_BACK) {
            if (!SCREEN_HOME.equals(current)) {
                showScreen(SCREEN_HOME);
                return true;
            }
            // stay on launcher
            return true;
        }
        if (keyCode == KeyEvent.KEYCODE_MENU) {
            showScreen(SCREEN_SETTINGS);
            return true;
        }
        if (keyCode == KeyEvent.KEYCODE_HOME) {
            showScreen(SCREEN_HOME);
            return true;
        }
        return super.onKeyDown(keyCode, event);
    }

    // ---------------- clocks / dates ----------------
    public void registerClock(TextView tv) {
        if (tv != null && !clocks.contains(tv)) clocks.add(tv);
        updateClocks();
    }

    public void registerDate(TextView tv) {
        if (tv != null && !dates.contains(tv)) dates.add(tv);
        updateDates();
    }

    private void startClockTicker() {
        ticker = new Runnable() {
            @Override public void run() {
                updateClocks();
                updateDates();
                handler.postDelayed(this, 5000);
            }
        };
        handler.post(ticker);
    }

    private void updateClocks() {
        String now = new SimpleDateFormat("HH:mm", Locale.getDefault()).format(new Date());
        for (TextView tv : clocks) tv.setText(now);
    }

    private void updateDates() {
        Locale pt = new Locale("pt", "BR");
        String s = new SimpleDateFormat("EEEE, d 'de' MMMM", pt).format(new Date());
        if (s.length() > 0) s = Character.toUpperCase(s.charAt(0)) + s.substring(1);
        for (TextView tv : dates) tv.setText(s);
    }

    @Override protected void onDestroy() {
        handler.removeCallbacksAndMessages(null);
        super.onDestroy();
    }

    // ---------------- wallpaper ----------------
    public void setWallpaper(final int idx) {
        final int safe = Math.max(0, Math.min(WALLPAPERS.length - 1, idx));
        DisplayMetrics dm = getResources().getDisplayMetrics();
        final Bitmap bmp = Fx.assetBitmapFit(this, WALLPAPERS[safe],
                dm.widthPixels, dm.heightPixels);
        if (bmp == null || wallpaperView == null) return;
        if (wallpaperView.getDrawable() == null) {
            wallpaperView.setImageBitmap(bmp);
            return;
        }
        wallpaperView.animate().alpha(0f).setDuration(180)
                .setListener(new AnimatorListenerAdapter() {
                    @Override public void onAnimationEnd(Animator a) {
                        wallpaperView.setImageBitmap(bmp);
                        wallpaperView.animate().alpha(1f).setDuration(420)
                                .setInterpolator(Fx.SPRING_SOFT).start();
                    }
                }).start();
    }

    // ---------------- apps ----------------
    public boolean hasPackage(String pkg) {
        try {
            getPackageManager().getPackageInfo(pkg, 0);
            return true;
        } catch (Throwable t) {
            return false;
        }
    }

    public Drawable getAppIcon(String pkg) {
        try {
            return getPackageManager().getApplicationIcon(pkg);
        } catch (Throwable t) {
            return null;
        }
    }

    public boolean launchPackage(String pkg) {
        try {
            PackageManager pm = getPackageManager();
            Intent intent = pm.getLaunchIntentForPackage(pkg);
            if (intent == null) {
                // TV apps may only expose the leanback launcher category
                Intent lean = new Intent(Intent.ACTION_MAIN);
                lean.addCategory(Intent.CATEGORY_LEANBACK_LAUNCHER);
                List<ResolveInfo> list = pm.queryIntentActivities(lean, 0);
                for (ResolveInfo ri : list) {
                    if (ri.activityInfo.packageName.equals(pkg)) {
                        intent = new Intent(Intent.ACTION_MAIN);
                        intent.setComponent(new ComponentName(pkg, ri.activityInfo.name));
                        break;
                    }
                }
            }
            if (intent == null) return false;
            intent.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
            startActivity(intent);
            return true;
        } catch (Throwable t) {
            return false;
        }
    }

    public List<AppEntry> getLaunchableApps() {
        List<AppEntry> out = new ArrayList<AppEntry>();
        try {
            PackageManager pm = getPackageManager();
            Set<String> seen = new HashSet<String>();
            String[] cats = {Intent.CATEGORY_LAUNCHER, Intent.CATEGORY_LEANBACK_LAUNCHER};
            for (String cat : cats) {
                Intent intent = new Intent(Intent.ACTION_MAIN);
                intent.addCategory(cat);
                List<ResolveInfo> list = pm.queryIntentActivities(intent, 0);
                for (ResolveInfo ri : list) {
                    String pkg = ri.activityInfo.packageName;
                    if (seen.contains(pkg)) continue;
                    seen.add(pkg);
                    AppEntry e = new AppEntry();
                    e.pkg = pkg;
                    e.cls = ri.activityInfo.name;
                    try { e.label = ri.loadLabel(pm).toString(); }
                    catch (Throwable t) { e.label = pkg; }
                    try { e.icon = ri.loadIcon(pm); }
                    catch (Throwable t) { e.icon = null; }
                    out.add(e);
                }
            }
        } catch (Throwable ignored) {}
        Collections.sort(out, new Comparator<AppEntry>() {
            @Override public int compare(AppEntry a, AppEntry b) {
                return a.label.toLowerCase(Locale.getDefault())
                        .compareTo(b.label.toLowerCase(Locale.getDefault()));
            }
        });
        return out;
    }

    public void toast(String msg) {
        try {
            Toast.makeText(this, msg, Toast.LENGTH_SHORT).show();
        } catch (Throwable ignored) {}
    }

    public void refreshProfiles() {
        if (homeScreen != null) homeScreen.refreshProfile();
    }
}
