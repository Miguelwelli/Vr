package br.com.miguel.liquidtv;

import android.content.Context;
import android.content.SharedPreferences;

/** Tiny persistent settings (profile, wallpaper...). */
public final class Store {
    private static final String PREF = "liquidtv_prefs";
    private Store() {}

    private static SharedPreferences sp(Context c) {
        return c.getSharedPreferences(PREF, Context.MODE_PRIVATE);
    }

    public static int wallpaper(Context c) {
        return sp(c).getInt("wallpaper", 0);
    }
    public static void setWallpaper(Context c, int v) {
        sp(c).edit().putInt("wallpaper", v).apply();
    }

    public static String profileName(Context c) {
        return sp(c).getString("name", "Miguel");
    }
    public static void setProfileName(Context c, String v) {
        sp(c).edit().putString("name", v).apply();
    }

    public static int profileColor(Context c) {
        return sp(c).getInt("color", 0);
    }
    public static void setProfileColor(Context c, int v) {
        sp(c).edit().putInt("color", v).apply();
    }

    public static boolean screensaver(Context c) {
        return sp(c).getBoolean("screensaver", true);
    }
    public static void setScreensaver(Context c, boolean v) {
        sp(c).edit().putBoolean("screensaver", v).apply();
    }

    // avatar gradient pairs (top, bottom)
    public static final int[][] AVATAR_COLORS = new int[][]{
            {0xFF5E9BFF, 0xFF7A4DFF},
            {0xFFFF7AC6, 0xFFFF4D6D},
            {0xFF30D158, 0xFF0091FF},
            {0xFFFFB340, 0xFFFF5E3A},
            {0xFFB06BFF, 0xFF5E5EFF},
    };
}
