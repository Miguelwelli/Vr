package br.lume.tv;

import static br.lume.tv.ControlDeck.*;

import android.app.NotificationManager;
import android.content.Context;
import android.content.SharedPreferences;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.media.AudioManager;
import android.os.SystemClock;
import android.provider.Settings;
import android.view.KeyEvent;

// This panel only exists in the launcher. Device-level changes stay in Android's own settings.
final class ControlCenter {
    final Launcher v;
    final HomeActivity host;
    final ControlDeck deck = new ControlDeck();
    final ControlGlass surface;
    final AudioManager audio;
    private long changed, pageStart, deadline, wakingKey = -1;
    private boolean asleep, wakeTouch;
    private final Runnable timeout = this::expire;
    private final Runnable readVolume = this::readAudio;

    // Descanso (item 2): paisagens cinematográficas + relógio, estilo aerial.
    // É descanso do launcher, não bloqueio seguro do sistema (sem PIN).
    private static final int[] SCENES = {
        R.drawable.descanso0, R.drawable.descanso1, R.drawable.descanso2, R.drawable.descanso3
    };
    private static final int[] SAVER_MINUTES = {1, 2, 5, 10, 0};
    private static final long SCENE_MS = 24000, FADE_MS = 3000;
    private final SharedPreferences prefs;
    private int saverMinutes;
    private Bitmap sceneA, sceneB;
    private int sceneIndex, sceneGen;
    private boolean loadingA, loadingB;
    private long saverStart, sceneStart, wakeStart;
    private String cachedDateSrc = "", cachedDate = "";
    private final android.graphics.Shader scrim =
            new android.graphics.LinearGradient(
                    0, 430, 0, 720, 0x00040a1c, 0x99040a1c,
                    android.graphics.Shader.TileMode.CLAMP);
    private final Runnable idle = this::expire;
    private final Runnable saverTick =
            new Runnable() {
                public void run() {
                  try {
                    if (!asleep || !v.active) return;
                    long t = Launcher.now();
                    if (t - sceneStart >= SCENE_MS) advanceScene(t);
                    else if (t - sceneStart >= SCENE_MS - 9000 && sceneB == null && !loadingB)
                        loadScene((sceneIndex + 1) % SCENES.length, false);
                    v.invalidate();
                  } catch (Throwable e) {
                    Safe.log(host, "saverTick", e);
                  } finally {
                    if (asleep && v.active) v.postDelayed(this, v.lite ? 125 : 83);
                  }
                }
            };

    ControlCenter(Launcher launcher) {
        v = launcher;
        host = v.host;
        surface = new ControlGlass(v);
        audio = (AudioManager) host.getSystemService(android.content.Context.AUDIO_SERVICE);
        prefs = host.getSharedPreferences("lume", Context.MODE_PRIVATE);
        saverMinutes = Safe.getInt(prefs, "descansoMin", 5, 0, 10);
        boolean known = false;
        for (int m : SAVER_MINUTES) known |= m == saverMinutes;
        if (!known) saverMinutes = 5;
        deck.saver = saverLabel();
    }

    private String saverLabel() {
        return saverMinutes == 0 ? "Nunca" : saverMinutes + " min";
    }

    // Inatividade no launcher: qualquer tecla/toque reagenda o descanso.
    void activity() {
        if (!asleep) armIdle();
    }

    private void armIdle() {
        v.removeCallbacks(idle);
        if (saverMinutes > 0 && v.active && !asleep)
            v.postDelayed(idle, saverMinutes * 60000L);
    }

    void open(boolean returning) {
        if (!returning) deck.show(GENERAL, TAB);
        surface.capture = true;
        changed = pageStart = 0;
        refresh();
        describe();
    }

    void describe() {
        v.setContentDescription(deck.description());
        v.invalidate();
    }

    void refresh() {
        if (v.mode != Launcher.CONTROLS) return;
        String network = host.network();
        deck.wired = network.equals("Cabo");
        boolean wifi = network.equals("Wi-Fi");
        deck.connection = deck.wired ? "Ethernet" : wifi ? "Wi-Fi" : "Rede";
        deck.status = deck.wired || wifi ? "Conectado" : network;
        deck.profile = host.profile;
        deck.light = v.lite;
        try {
            NotificationManager nm = (NotificationManager) host.getSystemService(android.content.Context.NOTIFICATION_SERVICE);
            deck.quiet = SdkCalls.quiet(nm);
        } catch (Throwable ignored) {
            deck.quiet = false;
        }
        if (deck.page == AUDIO) readAudio();
        if (deadline != 0) {
            long minutes = (deadline - SystemClock.elapsedRealtime() + 59999) / 60000;
            if (minutes <= 0) expire();
            else deck.remaining = minutes + " min";
        }
        v.invalidate();
    }

    void resume() {
        if (asleep) {
            sceneStart = saverStart = Launcher.now();
            if (sceneA == null && !loadingA) loadScene(sceneIndex, true);
            v.removeCallbacks(saverTick);
            v.postDelayed(saverTick, 66);
        } else armIdle();
        if (deadline != 0) {
            long left = deadline - SystemClock.elapsedRealtime();
            v.removeCallbacks(timeout);
            if (left > 0) v.postDelayed(timeout, left);
            else clearTimer();
        }
    }

    void pause() {
        v.removeCallbacks(timeout);
        v.removeCallbacks(readVolume);
        v.removeCallbacks(idle);
        v.removeCallbacks(saverTick);
        releaseScenes();
        wakingKey = -1;
        wakeTouch = false;
    }

    private void clearTimer() {
        v.removeCallbacks(timeout);
        deadline = 0;
        deck.remaining = "";
        if (deck.page == TIMER && deck.focus >= deck.length()) deck.show(TIMER, 0);
    }

    private void expire() {
        clearTimer();
        if (!v.active || asleep) return;
        v.editing = false;
        v.fromPanel = Launcher.MAIN;
        v.panel(Launcher.MAIN);
        v.overlayAmount = v.startOverlay = 0;
        asleep = true;
        wakeStart = 0;
        saverStart = sceneStart = Launcher.now();
        sceneIndex = v.theme % SCENES.length;
        v.setKeepScreenOn(true);
        v.setContentDescription("Descanso do Lume. Aperte qualquer tecla para voltar.");
        if (sceneA == null && !loadingA) loadScene(sceneIndex, true);
        v.removeCallbacks(saverTick);
        v.postDelayed(saverTick, 66);
        v.invalidate();
    }

    boolean sleeping() { return asleep; }

    void wake() {
        if (!asleep) return;
        asleep = false;
        wakeStart = Launcher.now(); // fade suave de saída sobre o launcher
        v.setKeepScreenOn(false);
        v.removeCallbacks(saverTick);
        v.release();
        v.resumeTime = Launcher.now();
        v.setContentDescription(v.current().name);
        v.postDelayed(this::releaseScenes, 560);
        armIdle();
        v.invalidate();
    }

    float wakeFade(long t) {
        if (asleep || wakeStart == 0) return 0;
        float f = 1 - v.progress(t, wakeStart, 480);
        return f <= 0 ? 0 : Launcher.ease(f);
    }

    private void releaseScenes() {
        if (asleep) return;
        sceneGen++;
        loadingA = loadingB = false;
        if (sceneA != null) sceneA.recycle();
        if (sceneB != null) sceneB.recycle();
        sceneA = sceneB = null;
    }

    // No máximo 2 bitmaps na memória, decodificados fora da thread de desenho.
    private void loadScene(final int index, final boolean first) {
        if (first) loadingA = true; else loadingB = true;
        final int gen = sceneGen;
        v.art.worker.execute(
                () -> {
                    BitmapFactory.Options opt = new BitmapFactory.Options();
                    opt.inPreferredConfig = Bitmap.Config.RGB_565;
                    opt.inSampleSize = v.art.low ? 2 : 1;
                    final Bitmap img =
                            BitmapFactory.decodeResource(host.getResources(), SCENES[index], opt);
                    new android.os.Handler(host.getMainLooper())
                            .post(
                                    () -> {
                                        if (first) loadingA = false; else loadingB = false;
                                        if (gen != sceneGen || !asleep) {
                                            if (img != null) img.recycle();
                                            return;
                                        }
                                        if (first) {
                                            if (sceneA != null) sceneA.recycle();
                                            sceneA = img;
                                        } else {
                                            if (sceneB != null) sceneB.recycle();
                                            sceneB = img;
                                        }
                                        v.invalidate();
                                    });
                });
    }

    private void advanceScene(long t) {
        sceneIndex = (sceneIndex + 1) % SCENES.length;
        sceneStart = t;
        if (sceneA != null) sceneA.recycle();
        sceneA = sceneB;
        sceneB = null;
        if (sceneA == null && !loadingA) loadScene(sceneIndex, true);
    }

    private void drawScene(Bitmap img, int index, float p, float alpha) {
        if (img == null || alpha <= 0) return;
        // Ken Burns lento, só transform: zoom 1.06 -> 1.13 com pan alternado.
        float zoom = 1.06f + 0.07f * Launcher.smooth(Launcher.clip(p));
        float w = 1280 * zoom, h = 720 * zoom;
        float dir = index % 2 == 0 ? 1 : -1;
        float x = (1280 - w) / 2 + dir * (p - .5f) * 34;
        float y = (720 - h) / 2 - (p - .5f) * 16;
        v.bitmap(img, x, y, w, h, alpha);
    }

    void drawSaver(long t, float alpha) {
        v.c.drawColor(0xff060d24);
        float enter = asleep ? Launcher.ease(v.progress(t, saverStart, 750)) : 1;
        float p = Launcher.clip((t - sceneStart) / (float) SCENE_MS);
        float fade = Launcher.smooth(Launcher.clip((t - sceneStart - (SCENE_MS - FADE_MS)) / (float) FADE_MS));
        drawScene(sceneA, sceneIndex, p, alpha * enter);
        if (fade > 0) drawScene(sceneB, sceneIndex + 1, fade * (FADE_MS / (float) SCENE_MS),
                alpha * enter * fade);
        // Véu cinematográfico p/ o relógio ler bem em qualquer paisagem.
        v.color(Glass.fade(0x38040a1c, alpha * enter));
        v.c.drawRect(0, 0, 1280, 720, v.paint);
        v.color(Glass.fade(Glass.WHITE, alpha * enter));
        v.paint.setShader(scrim);
        v.c.drawRect(0, 430, 1280, 720, v.paint);
        v.paint.setShader(null);
        float a = alpha * enter;
        if (!v.date.equals(cachedDateSrc)) {
            cachedDateSrc = v.date;
            cachedDate =
                    v.date.isEmpty()
                            ? ""
                            : Character.toUpperCase(v.date.charAt(0)) + v.date.substring(1);
        }
        String date = cachedDate;
        v.label(v.time, 640, 318, 152, v.thin, Glass.fade(Glass.WHITE, a), 0, 0);
        v.label(date, 640, 430, 31, v.normal, Glass.fade(0xe6f2f8ff, a), 0, 0);
        float pulse = .55f + .45f * (float) Math.sin(t / 1400.0);
        v.label("Aperte qualquer tecla para voltar", 640, 672, 19, v.normal,
                Glass.fade(0xcfe4f4ff, a * pulse), 0, 0);
    }

    boolean touchWake(int action) {
        if (action == android.view.MotionEvent.ACTION_DOWN) {
            wakeTouch = asleep;
            if (asleep) wake();
        }
        return wakeTouch;
    }

    boolean intercept(KeyEvent event) {
        int code = event.getKeyCode();
        if (asleep) {
            if (code == KeyEvent.KEYCODE_VOLUME_UP || code == KeyEvent.KEYCODE_VOLUME_DOWN
                    || code == KeyEvent.KEYCODE_VOLUME_MUTE) {
                if (event.getAction() == KeyEvent.ACTION_DOWN
                        && (code != KeyEvent.KEYCODE_VOLUME_MUTE || event.getRepeatCount() == 0)) v.volumeKey(code);
                return true; // volume ajusta sem acordar, com a pílula sobre o descanso
            }
            wakingKey = event.getDownTime();
            wake();
            return true; // a tecla que acorda é consumida, não abre app
        }
        if (event.getDownTime() == wakingKey) {
            if (event.getAction() == KeyEvent.ACTION_UP) wakingKey = -1;
            return true;
        }
        if (v.mode == Launcher.CONTROLS && deck.page == AUDIO
                && (code == KeyEvent.KEYCODE_VOLUME_UP || code == KeyEvent.KEYCODE_VOLUME_DOWN
                || code == KeyEvent.KEYCODE_VOLUME_MUTE)) {
            v.removeCallbacks(readVolume);
            v.postDelayed(readVolume, 85);
        }
        return false;
    }

    private void readAudio() {
        try {
            deck.maximum = Math.max(1, audio.getStreamMaxVolume(AudioManager.STREAM_MUSIC));
            deck.gain = audio.getStreamVolume(AudioManager.STREAM_MUSIC);
            deck.fixed = audio.isVolumeFixed();
            deck.percent = Math.round(deck.gain * 100f / deck.maximum) + "%";
        } catch (RuntimeException ignored) {
            deck.fixed = true;
        }
        v.invalidate();
    }

    void volume(int value) {
        if (deck.fixed) {
            host.show("Ajuste o volume pelo controle de áudio da TV.");
            return;
        }
        try {
            audio.setStreamVolume(AudioManager.STREAM_MUSIC,
                    Math.min(deck.maximum, Math.max(0, value)), 0);
        } catch (RuntimeException unavailable) {
            host.show("O Android não permite alterar o volume neste momento.");
        }
        readAudio();
        describe();
    }

    private void show(int page, int focus) {
        deck.show(page, focus);
        pageStart = Launcher.now();
        changed = 0;
        if (page == AUDIO) readAudio();
        describe();
    }

    boolean back() {
        if (!deck.upLevel()) return false;
        pageStart = Launcher.now();
        changed = 0;
        describe();
        return true;
    }

    void move(int dx, int dy) {
        if (dx != 0 && deck.page == AUDIO && deck.focus == 0) {
            volume(deck.gain + dx);
            return;
        }
        if (dx < 0 && deck.page > PROFILES) {
            back();
            return;
        }
        int old = deck.page, at = deck.focus;
        deck.move(dx, dy);
        if (old != deck.page) pageStart = Launcher.now();
        else if (at != deck.focus) changed = Launcher.now();
        describe();
    }

    boolean point(float x, float y, boolean click) {
        int hit = deck.hit(x, y);
        if (hit == BACK) {
            if (click) v.back();
            return false;
        }
        if (hit == NONE) return false;
        if (hit < TAB) {
            int tab = hit - FIRST_TAB;
            if (click || (deck.page <= PROFILES && tab != deck.page)) show(tab, TAB);
            else if (tab == deck.page && deck.focus != TAB) {
                deck.select(TAB);
                changed = Launcher.now();
                describe();
            }
            return true;
        }
        if (deck.focus != hit) {
            deck.select(hit);
            changed = Launcher.now();
            describe();
        }
        if (click) {
            if (deck.page == AUDIO && hit == 0 && x >= X + 60 && x <= X + 266 && !deck.fixed)
                volume(Math.round((x - X - 68) * deck.maximum / 189));
            else confirm();
        }
        return true;
    }

    private void next(int mode) {
        v.fromPanel = Launcher.CONTROLS;
        v.panel(mode);
    }

    void confirm() {
        int item = deck.focus;
        if (item == TAB) {
            move(0, 1);
            return;
        }
        switch (deck.page) {
            case GENERAL:
                switch (item) {
                    case SLEEP: show(POWER, 0); break;
                    case NETWORK:
                        if (deck.wired) host.system(Settings.ACTION_WIRELESS_SETTINGS);
                        else host.settings(0);
                        break;
                    case QUIET:
                        host.system("android.settings.ZEN_MODE_SETTINGS",
                                "android.settings.NOTIFICATION_SETTINGS", Settings.ACTION_SOUND_SETTINGS);
                        break;
                    case SOUND: show(AUDIO, 0); break;
                    case ALARM: show(TIMER, deadline == 0 ? 0 : MINUTES.length); break;
                    case PAD: host.system(Settings.ACTION_BLUETOOTH_SETTINGS); break;
                    case ACCESS: host.system(Settings.ACTION_ACCESSIBILITY_SETTINGS); break;
                    case PARENT: show(FAMILY, 0); break;
                    case SEARCH: next(Launcher.FIND); break;
                }
                break;
            case HOME:
                if (item == 0) next(Launcher.THEMES);
                if (item == 1) v.edit();
                if (item == 2) {
                    v.lite = !v.lite;
                    deck.light = v.lite;
                    v.switchTime = Launcher.now();
                    surface.capture = true;
                    v.data.prefs.edit().putBoolean("lite", v.lite).apply();
                    describe();
                }
                if (item == 3) host.settings(1);
                if (item == 4) host.settings(2);
                if (item == 5) next(Launcher.STORE);
                break;
            case PROFILES:
                if (item != host.profile) {
                    clearTimer();
                    host.switchProfile(item);
                } else v.panel(Launcher.MAIN);
                break;
            case POWER:
                if (item == 0) expire();
                else if (item == 1) {
                    int at = 0;
                    for (int i = 0; i < SAVER_MINUTES.length; i++)
                        if (SAVER_MINUTES[i] == saverMinutes) at = i;
                    saverMinutes = SAVER_MINUTES[(at + 1) % SAVER_MINUTES.length];
                    prefs.edit().putInt("descansoMin", saverMinutes).apply();
                    deck.saver = saverLabel();
                    armIdle();
                    describe();
                } else host.system(Settings.ACTION_DISPLAY_SETTINGS);
                break;
            case AUDIO:
                if (item == 1) host.system(Settings.ACTION_BLUETOOTH_SETTINGS);
                else host.system(Settings.ACTION_SOUND_SETTINGS);
                break;
            case TIMER:
                clearTimer();
                if (item < MINUTES.length) {
                    long delay = MINUTES[item] * 60000L;
                    deadline = SystemClock.elapsedRealtime() + delay;
                    deck.remaining = MINUTES[item] + " min";
                    v.postDelayed(timeout, delay);
                }
                show(GENERAL, ALARM);
                break;
            case FAMILY:
                host.settings(2);
                break;
        }
    }

    void draw(float amount, long t, float press) {
        deck.time = v.time;
        surface.draw(deck, amount, Launcher.ease(v.progress(t, changed, 175)),
                v.held && v.mode == Launcher.CONTROLS ? press : 0,
                Launcher.ease(v.progress(t, v.switchTime, 210)),
                Launcher.ease(v.progress(t, pageStart, 220)));
    }

    boolean animating(long t) {
        return v.mode == Launcher.CONTROLS
                && (v.progress(t, changed, 175) < 1 || v.progress(t, pageStart, 220) < 1);
    }
}
