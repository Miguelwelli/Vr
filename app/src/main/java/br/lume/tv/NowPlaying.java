package br.lume.tv;

import android.app.Activity;
import android.content.ComponentName;
import android.content.Context;
import android.content.Intent;
import android.content.pm.ApplicationInfo;
import android.content.pm.PackageManager;
import android.graphics.Bitmap;
import android.media.MediaMetadata;
import android.media.session.MediaController;
import android.media.session.MediaSessionManager;
import android.media.session.PlaybackState;
import android.os.Handler;
import android.os.Looper;
import android.os.SystemClock;
import android.provider.Settings;
import android.view.KeyEvent;

import java.util.ArrayList;
import java.util.Collections;
import java.util.Comparator;
import java.util.HashMap;
import java.util.HashSet;
import java.util.List;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;

/**
 * Leitura real do que está tocando e do que ficou pela metade.
 *
 * <p>Duas fontes, nesta ordem de confiança:
 *
 * <ol>
 *   <li><b>MediaSessionManager</b> — as sessões de mídia publicadas pelos outros apps (YouTube,
 *       Netflix, Spotify, VLC). Depende do acesso a notificações, pedido na primeira execução.
 *   <li><b>Lume Música</b> — o player interno do launcher, que informa estado pela ponte da
 *       WebView.
 * </ol>
 *
 * <p>Nada é inventado: se nenhuma sessão existir e o player interno nunca tocou, {@link #now()} é
 * {@code null} e a seção "Tocando agora" não aparece. O mesmo vale para "Continuar assistindo",
 * que só lista sessões com duração e posição conhecidas.
 */
final class NowPlaying {
    static final int PREV = 0, TOGGLE = 1, NEXT = 2;

    /** Duração mínima para uma sessão entrar em "Continuar assistindo". */
    private static final long MIN_DURATION = 60000L;
    /** Progresso mínimo e máximo, em fração, para valer como "continuar". */
    private static final float MIN_FRACTION = .02f, MAX_FRACTION = .985f;

    static final class Track {
        String key = "", pkg = "", app = "", title = "", subtitle = "";
        Bitmap art;
        long position, duration, updated;
        boolean playing, system;
        MediaController controller;

        /** Fração de progresso, 0 a 1. Zero quando a duração é desconhecida. */
        float fraction() {
            if (duration <= 0) return 0;
            return Math.max(0f, Math.min(1f, position / (float) duration));
        }
    }

    private final HomeActivity host;
    private final Runnable changed;
    private final Handler ui = new Handler(Looper.getMainLooper());
    private final ArrayList<Track> sessions = new ArrayList<>();
    private final HashMap<String, String> labels = new HashMap<>();
    private final HashMap<String, Bitmap> arts = new HashMap<>();
    private final HashSet<String> loading = new HashSet<>();
    private final ExecutorService worker = Executors.newSingleThreadExecutor();
    private final Comparator<Track> recent =
            new Comparator<Track>() {
                public int compare(Track a, Track b) {
                    if (a.playing != b.playing) return a.playing ? -1 : 1;
                    return Long.compare(b.updated, a.updated);
                }
            };

    private MediaSessionManager manager;
    private ComponentName listener;
    private MediaSessionManager.OnActiveSessionsChangedListener listenerCallback;
    private final ArrayList<Track> watching = new ArrayList<>();
    private Track current;
    private boolean registered, granted, closed;
    private long polled;

    NowPlaying(HomeActivity host, Runnable changed) {
        this.host = host;
        this.changed = changed;
    }

    // ---- Ciclo de vida -------------------------------------------------------

    void start() {
        if (closed) return;
        connect();
        refresh();
        ui.removeCallbacks(poll);
        ui.postDelayed(poll, 1000);
    }

    void stop() {
        ui.removeCallbacks(poll);
    }

    void close() {
        closed = true;
        ui.removeCallbacksAndMessages(null);
        if (manager != null && listenerCallback != null && registered) {
            try {
                manager.removeOnActiveSessionsChangedListener(listenerCallback);
            } catch (Throwable ignored) {
            }
        }
        registered = false;
        worker.shutdownNow();
    }

    private boolean connect() {
        if (manager != null && listener != null) return true;
        try {
            manager = (MediaSessionManager) host.getSystemService(Context.MEDIA_SESSION_SERVICE);
            listener = new ComponentName(host, MediaService.class);
            listenerCallback =
                    new MediaSessionManager.OnActiveSessionsChangedListener() {
                        public void onActiveSessionsChanged(List<MediaController> controllers) {
                            try {
                                read(controllers);
                            } catch (Throwable e) {
                                Safe.log(host, "sessions-changed", e);
                            }
                        }
                    };
        } catch (Throwable e) {
            Safe.log(host, "sessions-service", e);
            manager = null;
        }
        if (manager == null) return false;
        try {
            manager.addOnActiveSessionsChangedListener(listenerCallback, null, ui);
            registered = true;
            return true;
        } catch (Throwable e) {
            // Sem acesso a notificações o registro falha; a lista fica vazia e a seção some.
            Safe.log(host, "sessions-listen", e);
            return false;
        }
    }

    /** true quando o launcher pode ler as sessões dos outros apps. */
    static boolean granted(Context ctx) {
        try {
            String enabled =
                    Settings.Secure.getString(
                            ctx.getContentResolver(), "enabled_notification_listeners");
            return enabled != null && enabled.contains(ctx.getPackageName() + "/");
        } catch (Throwable e) {
            return false;
        }
    }

    /** Abre a tela do Android onde o acesso a notificações é concedido. */
    static void request(Activity activity) {
        String[] keys = {
            "android.settings.ACTION_NOTIFICATION_LISTENER_SETTINGS", Settings.ACTION_SETTINGS
        };
        for (String key : keys) {
            try {
                Intent i = new Intent(key);
                i.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
                activity.startActivity(i);
                return;
            } catch (Throwable ignored) {
                // TV Box antiga pode não expor a tela; tenta a seguinte.
            }
        }
    }

    // ---- Leitura das sessões -------------------------------------------------

    private void refresh() {
        if (closed) return;
        granted = granted(host);
        List<MediaController> list = null;
        if (manager == null) connect();
        if (manager != null && listener != null) {
            try {
                list = manager.getActiveSessions(listener);
            } catch (SecurityException e) {
                granted = false;
            } catch (Throwable e) {
                Safe.log(host, "sessions-read", e);
            }
        }
        read(list);
    }

    private void read(List<MediaController> controllers) {
        if (closed) return;
        ArrayList<Track> found = new ArrayList<>();
        if (controllers != null) {
            for (int i = 0; i < controllers.size(); i++) {
                MediaController controller = controllers.get(i);
                if (controller == null) continue;
                try {
                    Track track = read(controller);
                    if (track != null) found.add(track);
                } catch (Throwable e) {
                    Safe.log(host, "sessions-track", e);
                }
            }
        }
        sessions.clear();
        sessions.addAll(found);
        applied();
    }

    private Track read(MediaController controller) {
        MediaMetadata meta = controller.getMetadata();
        if (meta == null) return null;
        String title = text(meta, MediaMetadata.METADATA_KEY_TITLE);
        if (title.isEmpty()) title = text(meta, MediaMetadata.METADATA_KEY_DISPLAY_TITLE);
        if (title.isEmpty()) title = text(meta, MediaMetadata.METADATA_KEY_ALBUM);
        if (title.isEmpty()) return null;
        String artist = text(meta, MediaMetadata.METADATA_KEY_ARTIST);
        if (artist.isEmpty()) artist = text(meta, MediaMetadata.METADATA_KEY_ALBUM_ARTIST);
        String album = text(meta, MediaMetadata.METADATA_KEY_ALBUM);

        Track track = new Track();
        track.system = true;
        track.controller = controller;
        track.pkg = controller.getPackageName();
        track.app = label(track.pkg);
        track.title = title;
        track.subtitle = artist.isEmpty() ? album : (album.isEmpty() || album.equals(artist)
                ? artist : artist + "  ·  " + album);
        if (track.subtitle == null) track.subtitle = "";
        track.key = track.pkg + "|" + title;

        PlaybackState state = controller.getPlaybackState();
        if (state != null) {
            track.playing = state.getState() == PlaybackState.STATE_PLAYING;
            long position = Math.max(0, state.getPosition());
            if (track.playing) {
                long since = state.getLastPositionUpdateTime();
                if (since > 0) position += Math.max(0, SystemClock.elapsedRealtime() - since);
            }
            track.position = position;
            track.updated = state.getLastPositionUpdateTime();
        }
        long duration = meta.getLong(MediaMetadata.METADATA_KEY_DURATION);
        if (duration > 0) track.duration = duration;
        if (track.updated <= 0) track.updated = SystemClock.elapsedRealtime();
        track.art = art(track.key, meta);
        return track;
    }

    private static String text(MediaMetadata meta, String key) {
        try {
            CharSequence value = meta.getText(key);
            if (value == null) return "";
            return value.toString().replace('\n', ' ').trim();
        } catch (Throwable e) {
            return "";
        }
    }

    /** Nome do app que publicou a sessão, com cache. Lido fora da thread de interface. */
    private String label(final String pkg) {
        String known = labels.get(pkg);
        if (known != null) return known;
        String fallback = pkg;
        try {
            PackageManager pm = host.getPackageManager();
            ApplicationInfo info = pm.getApplicationInfo(pkg, 0);
            CharSequence name = pm.getApplicationLabel(info);
            if (name != null && name.length() > 0) fallback = name.toString().trim();
        } catch (Throwable ignored) {
        }
        labels.put(pkg, fallback);
        return fallback;
    }

    private Bitmap art(final String key, MediaMetadata meta) {
        Bitmap known = arts.get(key);
        if (known != null && !known.isRecycled()) return known;
        Bitmap source = null;
        try {
            source = meta.getBitmap(MediaMetadata.METADATA_KEY_ART);
            if (source == null) source = meta.getBitmap(MediaMetadata.METADATA_KEY_ALBUM_ART);
            if (source == null && meta.getDescription() != null)
                source = meta.getDescription().getIconBitmap();
        } catch (Throwable ignored) {
            source = null;
        }
        if (source == null) return null;
        if (source.getWidth() >= 64 && source.getWidth() <= 512 && source.getHeight() <= 512) {
            arts.put(key, source);
            return source;
        }
        if (!loading.add(key)) return null;
        final Bitmap big = source;
        final int width = source.getWidth(), height = source.getHeight();
        try {
            worker.execute(
                    () -> {
                        Bitmap small = null;
                        try {
                            float scale = Math.min(1f, 384f / Math.max(width, height));
                            small =
                                    Bitmap.createScaledBitmap(
                                            big,
                                            Math.max(1, Math.round(width * scale)),
                                            Math.max(1, Math.round(height * scale)),
                                            true);
                        } catch (Throwable ignored) {
                            small = null;
                        }
                        final Bitmap result = small;
                        ui.post(
                                () -> {
                                    if (closed) return;
                                    loading.remove(key);
                                    if (result != null) arts.put(key, result);
                                    changed.run();
                                });
                    });
        } catch (Throwable e) {
            loading.remove(key);
        }
        return null;
    }

    // ---- Estado publicado para a interface -----------------------------------

    /** Recalcula "Tocando agora" e "Continuar assistindo". Roda na thread principal. */
    private void applied() {
        Collections.sort(sessions, recent);
        current = pick();
        watching.clear();
        for (int i = 0; i < sessions.size() && watching.size() < 6; i++) {
            Track track = sessions.get(i);
            if (track.duration < MIN_DURATION) continue;
            if (current != null && current.system && track.key.equals(current.key)) continue;
            float fraction = track.fraction();
            if (fraction < MIN_FRACTION || fraction > MAX_FRACTION) continue;
            watching.add(track);
        }
        changed.run();
    }

    private Track pick() {
        for (Track track : sessions) if (track.playing) return track;
        Music music = host.music;
        if (music != null && music.nowPlaying()) return internal();
        if (!sessions.isEmpty()) return sessions.get(0);
        return null;
    }

    /** Sessão do player interno, no mesmo formato das sessões do sistema. */
    private Track internal() {
        Music music = host.music;
        if (music == null) return null;
        Track track = new Track();
        track.system = false;
        track.pkg = host.getPackageName();
        track.app = "Lume Música";
        track.title = music.title == null ? "" : music.title;
        track.subtitle = music.subtitle == null ? "" : music.subtitle;
        track.art = music.cover;
        track.position = (long) Math.max(0, music.position);
        track.duration = (long) Math.max(0, music.duration);
        track.playing = music.playing;
        track.updated = SystemClock.elapsedRealtime();
        track.key = "internal|" + track.title;
        return track.title.isEmpty() ? null : track;
    }

    Track now() {
        if (current == null) return null;
        if (!current.system) {
            Track fresh = internal();
            if (fresh == null) return current;
            current = fresh;
        }
        return current;
    }

    List<Track> watching() {
        return watching;
    }

    boolean granted() {
        return granted;
    }

    // ---- Comandos ------------------------------------------------------------

    void command(int what) {
        Track track = now();
        if (track == null) return;
        if (!track.system) {
            if (host.music == null) return;
            host.music.command(what == PREV ? "prev" : what == NEXT ? "next" : "toggle");
            return;
        }
        MediaController controller = track.controller;
        if (controller == null) return;
        try {
            MediaController.TransportControls controls = controller.getTransportControls();
            if (controls == null) return;
            if (what == PREV) controls.skipToPrevious();
            else if (what == NEXT) controls.skipToNext();
            else if (track.playing) controls.pause();
            else controls.play();
            track.playing = what == TOGGLE ? !track.playing : track.playing;
            changed.run();
        } catch (Throwable e) {
            Safe.log(host, "sessions-command", e);
        }
    }

    /** Teclas de mídia do controle remoto vão direto para a sessão ativa. */
    boolean mediaKey(KeyEvent event) {
        if (now() == null) return false;
        int code = event.getKeyCode();
        int what;
        switch (code) {
            case KeyEvent.KEYCODE_MEDIA_PLAY_PAUSE: what = TOGGLE; break;
            case KeyEvent.KEYCODE_MEDIA_PLAY:
                what = now() != null && now().playing ? -1 : TOGGLE;
                break;
            case KeyEvent.KEYCODE_MEDIA_PAUSE:
                what = now() != null && now().playing ? TOGGLE : -1;
                break;
            case KeyEvent.KEYCODE_MEDIA_NEXT: what = NEXT; break;
            case KeyEvent.KEYCODE_MEDIA_PREVIOUS: what = PREV; break;
            default: return false;
        }
        if (what >= 0 && event.getAction() == KeyEvent.ACTION_DOWN && event.getRepeatCount() == 0)
            command(what);
        return true;
    }

    /** Pílula "Ouvir": abre o app que está tocando. */
    void open() {
        Track track = now();
        if (track == null) return;
        if (!track.system) {
            if (host.music != null) host.music.openPlayer();
            return;
        }
        Intent launch = launchIntent(track.pkg);
        if (launch != null) {
            try {
                launch.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
                host.startActivity(launch);
                return;
            } catch (Throwable e) {
                Safe.log(host, "sessions-open", e);
            }
        }
        host.show("Este app não pode ser aberto pela tela inicial.");
    }

    /**
     * Intent de abertura do app que publicou a sessão.
     *
     * <p>Muitos apps de TV só declaram a atividade LEANBACK, e nesse caso
     * {@code getLaunchIntentForPackage()} devolve nulo. Por isso a procura começa pela atividade
     * leanback e só depois tenta a comum.
     */
    Intent launchIntent(String pkg) {
        PackageManager pm = host.getPackageManager();
        try {
            Intent leanback = pm.getLeanbackLaunchIntentForPackage(pkg);
            if (leanback != null) return leanback;
        } catch (Throwable ignored) {
        }
        try {
            return pm.getLaunchIntentForPackage(pkg);
        } catch (Throwable e) {
            Safe.log(host, "sessions-launch", e);
            return null;
        }
    }

    /** Chamado quando a ponte do player interno informa um novo segundo. */
    void internalChanged() {
        if (closed) return;
        if (current == null || !current.system) applied();
    }

    // ---- Atualização do progresso -------------------------------------------

    private final Runnable poll =
            new Runnable() {
                public void run() {
                    try {
                        if (closed) return;
                        long now = SystemClock.elapsedRealtime();
                        boolean moved = false;
                        for (int i = 0; i < sessions.size(); i++) {
                            Track track = sessions.get(i);
                            if (!track.system || track.controller == null) continue;
                            PlaybackState state = track.controller.getPlaybackState();
                            if (state == null) continue;
                            boolean playing = state.getState() == PlaybackState.STATE_PLAYING;
                            long position = Math.max(0, state.getPosition());
                            if (playing && state.getLastPositionUpdateTime() > 0)
                                position += Math.max(
                                        0, now - state.getLastPositionUpdateTime());
                            if ((position / 1000) != (track.position / 1000)
                                    || playing != track.playing
                                    || track.duration <= 0) {
                                track.position = position;
                                track.playing = playing;
                                try {
                                    MediaMetadata meta = track.controller.getMetadata();
                                    if (meta != null
                                            && track.duration <= 0
                                            && meta.getLong(MediaMetadata.METADATA_KEY_DURATION) > 0)
                                        track.duration =
                                                meta.getLong(MediaMetadata.METADATA_KEY_DURATION);
                                } catch (Throwable ignored) {
                                }
                                moved = true;
                            }
                        }
                        // A cada quatro segundos vale reler a lista: apps que abrem e fecham
                        // sessões nem sempre disparam o observador em firmwares antigos.
                        if (now - polled > 4000) {
                            polled = now;
                            refresh();
                        } else if (moved) {
                            Collections.sort(sessions, recent);
                            current = pick();
                            changed.run();
                        }
                    } catch (Throwable e) {
                        Safe.log(host, "sessions-poll", e);
                    } finally {
                        if (!closed) ui.postDelayed(this, 1000);
                    }
                }
            };
}
