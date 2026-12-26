package br.com.miguel.liquidtv;

import android.content.ComponentName;
import android.content.Context;
import android.graphics.Bitmap;
import android.media.MediaMetadata;
import android.media.session.MediaController;
import android.media.session.MediaSessionManager;
import android.media.session.PlaybackState;
import android.os.Handler;
import android.os.Looper;
import android.os.SystemClock;

import java.util.ArrayList;
import java.util.List;

/**
 * Music state shared by the home mini-player and the full player screen.
 * Tries to mirror the real system media session (Spotify, YouTube Music...)
 * when notification access is granted; otherwise runs a lively demo engine.
 */
public final class Player {
    public interface Listener { void onStateChanged(); }

    public static final class Track {
        public final String title, artist, album;
        public final long durationMs;
        Track(String t, String a, String al, long d) {
            title = t; artist = a; album = al; durationMs = d;
        }
    }

    private static final Track[] DEMO = new Track[]{
            new Track("Música de exemplo", "Artista", "Demo", 204000L),
            new Track("Na Laje", "Nilo · Busca", "Busca", 222000L),
            new Track("Letra / Let's Go...", "Nilo · Busca", "Busca", 201000L),
    };

    private static Player instance;
    public static synchronized Player get() {
        if (instance == null) instance = new Player();
        return instance;
    }

    // public state (read by UI)
    public String title = DEMO[0].title;
    public String artist = DEMO[0].artist;
    public String album = DEMO[0].album;
    public long durationMs = DEMO[0].durationMs;
    public long positionMs = 72000L;
    public boolean playing = true;
    public boolean shuffle = false;
    public boolean repeat = false;
    public boolean muted = false;
    public boolean realSession = false;
    public Bitmap artwork = null;

    private int demoIndex = 0;
    private MediaController controller = null;
    private final List<Listener> listeners = new ArrayList<Listener>();
    private final Handler handler = new Handler(Looper.getMainLooper());
    private Runnable ticker;
    private boolean tickerRunning = false;

    private Player() {}

    public void addListener(Listener l) { if (!listeners.contains(l)) listeners.add(l); }
    public void removeListener(Listener l) { listeners.remove(l); }

    private void notifyChanged() {
        for (Listener l : new ArrayList<Listener>(listeners)) l.onStateChanged();
    }

    public void startTicker() {
        if (tickerRunning) return;
        tickerRunning = true;
        ticker = new Runnable() {
            @Override public void run() {
                tick();
                handler.postDelayed(this, 300);
            }
        };
        handler.post(ticker);
    }

    private void tick() {
        if (realSession && controller != null) {
            syncFromController();
            return;
        }
        if (playing) {
            positionMs += 300;
            if (positionMs >= durationMs) {
                if (repeat) {
                    positionMs = 0;
                } else {
                    next(true);
                    return;
                }
            }
            notifyChanged();
        }
    }

    // ---- transport ----
    public void toggle() {
        if (realSession && controller != null) {
            try {
                if (playing) controller.getTransportControls().pause();
                else controller.getTransportControls().play();
            } catch (Throwable ignored) {}
            playing = !playing;
            notifyChanged();
            return;
        }
        playing = !playing;
        notifyChanged();
    }

    public void next() { next(false); }

    private void next(boolean fromEnd) {
        if (realSession && controller != null) {
            try { controller.getTransportControls().skipToNext(); } catch (Throwable ignored) {}
            return;
        }
        demoIndex = (demoIndex + 1) % DEMO.length;
        applyTrack(DEMO[demoIndex]);
        positionMs = 0;
        notifyChanged();
    }

    public void prev() {
        if (realSession && controller != null) {
            try { controller.getTransportControls().skipToPrevious(); } catch (Throwable ignored) {}
            return;
        }
        if (positionMs > 3000) {
            positionMs = 0;
        } else {
            demoIndex = (demoIndex - 1 + DEMO.length) % DEMO.length;
            applyTrack(DEMO[demoIndex]);
            positionMs = 0;
        }
        notifyChanged();
    }

    public void seekTo(long ms) {
        if (ms < 0) ms = 0;
        if (ms > durationMs) ms = durationMs;
        if (realSession && controller != null) {
            try { controller.getTransportControls().seekTo(ms); } catch (Throwable ignored) {}
        }
        positionMs = ms;
        notifyChanged();
    }

    public void seekBy(long delta) {
        seekTo(positionMs + delta);
    }

    /** "Up next" hint shown under the player. */
    public String nextHint() {
        if (realSession) {
            return album != null && album.length() > 0 ? album : "A seguir";
        }
        Track n = DEMO[(demoIndex + 1) % DEMO.length];
        return n.title + " · " + n.artist;
    }

    private void applyTrack(Track t) {
        title = t.title; artist = t.artist; album = t.album; durationMs = t.durationMs;
        artwork = null;
    }

    // ---- real media session ----
    /** Attempt to attach to active media session. Safe to call repeatedly. */
    public void attachReal(Context ctx) {
        try {
            MediaSessionManager msm = (MediaSessionManager)
                    ctx.getSystemService(Context.MEDIA_SESSION_SERVICE);
            if (msm == null) return;
            List<MediaController> ctrls = msm.getActiveSessions(
                    new ComponentName(ctx, NotifListener.class));
            if (ctrls == null || ctrls.isEmpty()) return;
            MediaController chosen = null;
            for (MediaController mc : ctrls) {
                if (mc.getMetadata() != null && mc.getMetadata().getString(MediaMetadata.METADATA_KEY_TITLE) != null) {
                    chosen = mc;
                    break;
                }
                if (chosen == null) chosen = mc;
            }
            if (chosen == null) return;
            controller = chosen;
            realSession = true;
            syncFromController();
        } catch (Throwable ignored) {
            // no notification access yet -> demo mode stays
            controller = null;
            realSession = false;
        }
    }

    private void syncFromController() {
        try {
            MediaMetadata md = controller.getMetadata();
            if (md != null) {
                String t = md.getString(MediaMetadata.METADATA_KEY_TITLE);
                if (t != null) title = t;
                String ar = md.getString(MediaMetadata.METADATA_KEY_ARTIST);
                if (ar == null) ar = md.getString(MediaMetadata.METADATA_KEY_ALBUM_ARTIST);
                if (ar == null) ar = md.getString(MediaMetadata.METADATA_KEY_DISPLAY_SUBTITLE);
                if (ar != null) artist = ar;
                String al = md.getString(MediaMetadata.METADATA_KEY_ALBUM);
                if (al != null) album = al;
                long d = md.getLong(MediaMetadata.METADATA_KEY_DURATION);
                if (d > 0) durationMs = d;
                Bitmap art = md.getBitmap(MediaMetadata.METADATA_KEY_ALBUM_ART);
                if (art == null) art = md.getBitmap(MediaMetadata.METADATA_KEY_DISPLAY_ICON);
                if (art != null) artwork = art;
            }
            PlaybackState ps = controller.getPlaybackState();
            if (ps != null) {
                playing = ps.getState() == PlaybackState.STATE_PLAYING;
                long pos = ps.getPosition();
                if (playing) {
                    long elapsed = SystemClock.elapsedRealtime() - ps.getLastPositionUpdateTime();
                    pos = pos + (long) (elapsed * ps.getPlaybackSpeed());
                }
                positionMs = pos;
            }
            notifyChanged();
        } catch (Throwable ignored) {}
    }
}
