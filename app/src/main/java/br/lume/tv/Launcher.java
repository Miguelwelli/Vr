package br.lume.tv;

import static android.view.KeyEvent.*;

import android.content.Intent;
import android.graphics.*;
import android.os.*;
import android.view.*;

import java.text.SimpleDateFormat;
import java.util.*;

/**
 * Tela inicial do Lume TV — layout "Azul Lume".
 *
 * <p>Tudo é desenhado no Canvas, numa base de 1280 × 720 escalada de forma uniforme, com margens
 * seguras para o recorte das TVs. O layout segue a referência aprovada:
 *
 * <ul>
 *   <li>topo esquerdo: pílulas Store, Apps e Configurações;
 *   <li>topo direito: hora real, data em português, Wi-Fi e armazenamento reais;
 *   <li>meio esquerdo: "Tocando agora" com capa, título, artista, transporte e progresso;
 *   <li>meio direito: "Continuar assistindo", só com dados lidos de sessões de mídia;
 *   <li>rodapé: painel de vidro com seis apps favoritos.
 * </ul>
 *
 * <p>O foco é um estado explícito ({@link #zone} + {@link #col}) e as quatro direções sempre têm
 * destino definido, com o mouse reaproveitando a mesma hit-test do controle remoto.
 */
final class Launcher extends Glass {
    // ---- Modos de tela -------------------------------------------------------
    static final int MAIN = 0,
            CONTROLS = 1,
            THEMES = 2,
            PIN = 3,
            FIND = 4,
            TIME = 5,
            RECENTS = 6,
            STORE = 7,
            APPS = 8;

    // ---- Zonas de foco da tela inicial --------------------------------------
    static final int Z_PILLS = 0, Z_STATE = 1, Z_NOW = 2, Z_WATCH = 3, Z_DOCK = 4;

    // ---- Layout (base 1280 × 720) -------------------------------------------
    static final float MARGIN = 64;
    static final float PILL_Y = 34, PILL_H = 46;
    static final float[] PILL_W = {122, 114, 208};
    static final float[] PILL_X = {MARGIN, MARGIN + 136, MARGIN + 262};
    static final String[] PILL_NAMES = {"Store", "Apps", "Configurações"};

    static final float CLOCK_RIGHT = 1116, DISK_Y = 54, DISK_R = 18;
    static final float DISK_WIFI = 1150, DISK_STORAGE = 1198;

    static final float COVER_X = MARGIN, COVER_Y = 206, COVER_S = 152, COVER_R = 20;
    static final float NOW_TEXT = 244, NOW_RIGHT = 624;
    static final float EYEBROW_Y = 230, TITLE_Y = 284, SUB_Y = 316;

    static final float WATCH_X = 680, WATCH_LABEL_Y = 226, WATCH_Y = 244;
    static final float WATCH_W = 236, WATCH_H = 133, WATCH_GAP = 16;

    static final float BAR_X = MARGIN, BAR_Y = 462, BAR_W = 1088;

    static final float DOCK_LABEL_Y = 508, DOCK_X = MARGIN, DOCK_Y = 520;
    static final float DOCK_W = 1152, DOCK_H = 164, DOCK_R = 36;
    static final float CARD_W = 176, CARD_H = 136, CARD_STEP = 190, CARD_X0 = 77, CARD_Y = 534;

    static final float GRID_X = MARGIN, GRID_Y = 172, GRID_W = 176, GRID_H = 99;
    static final float GRID_DX = 192, GRID_DY = 124;

    static final int THEME_GRADIENT = 4;

    static final String KEYS = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
    static final String[] EDITKEYS = {"Espaço", "Apagar", "Limpar"};
    static final String[] KEYLABELS = new String[36];

    static {
        for (int i = 0; i < 36; i++) KEYLABELS[i] = KEYS.substring(i, i + 1);
    }

    final HomeActivity host;
    final Catalog data;
    final Artwork art;
    final NowPlaying media;
    final Locale pt = new Locale("pt", "BR");
    final SimpleDateFormat hourFmt = new SimpleDateFormat("HH:mm", pt);
    final SimpleDateFormat dayFmt = new SimpleDateFormat("EEEE, d 'de' MMMM", pt);

    final ControlCenter centerPanel;
    final Store store;
    final NowControls controls = new NowControls();
    final ArrayList<Catalog.Item> matches = new ArrayList<>();
    final HashMap<String, Shader> cardShades = new HashMap<>();

    String time = "", date = "", netLabel = "Wi-Fi", storageLabel = "", query = "";
    float storageUsed, wifiStrength = 1f;

    int mode = MAIN, displayed = MAIN, theme = THEME_GRADIENT, oldTheme = THEME_GRADIENT;
    int fromPanel = MAIN, zone = Z_DOCK, col = 0, row = 0, lastDock = 0, prevCol = 0;
    int watchOffset = 0, watchFrom = 0, watchTo = 0;
    int option, previousOption, keyIndex, resultIndex;
    boolean lite, active, animations, editing, confirmed, held, touching, swiped, resultFocus;
    float scroll, overlayAmount, startOverlay, offsetX, offsetY, sx, sy, touchX, touchY, watchShift;
    long start,
            selection,
            scrollStart,
            popup,
            wallStart,
            optionStart,
            resumeTime,
            pressTime,
            switchTime,
            keyTime,
            watchStart,
            stateRead;
    int oldKey, oldResult;
    boolean oldResultFocus;
    Catalog.Item pinned;

    final Runnable ticker =
            new Runnable() {
                public void run() {
                    if (!active) return;
                    try {
                        Date now = new Date();
                        hourFmt.setTimeZone(TimeZone.getDefault());
                        dayFmt.setTimeZone(TimeZone.getDefault());
                        String newTime = hourFmt.format(now);
                        boolean changed = !newTime.equals(time);
                        time = newTime;
                        String raw = dayFmt.format(now);
                        date = raw.isEmpty()
                                ? raw
                                : Character.toUpperCase(raw.charAt(0)) + raw.substring(1);
                        readState();
                        centerPanel.refresh();
                        if (changed) invalidate();
                    } catch (Throwable e) {
                        Safe.log(host, "ticker", e);
                    } finally {
                        if (active) postDelayed(this, 30000 - System.currentTimeMillis() % 30000);
                    }
                }
            };

    final Runnable hold =
            new Runnable() {
                public void run() {
                    try {
                        if (!held || mode != MAIN || confirmed) return;
                        if (zone != Z_DOCK) return;
                        confirmed = true;
                        held = false;
                        edit();
                    } catch (Throwable e) {
                        Safe.log(host, "hold", e);
                    }
                }
            };

    Launcher(HomeActivity a, Catalog d, Artwork graphics) {
        super(a);
        host = a;
        data = d;
        art = graphics;
        centerPanel = new ControlCenter(this);
        store = new Store(this);
        media =
                new NowPlaying(
                        a,
                        () -> {
                            try {
                                if (active) invalidate();
                            } catch (Throwable e) {
                                Safe.log(host, "media-changed", e);
                            }
                        });
        setFocusable(true);
        setFocusableInTouchMode(true);
        setClickable(true);
        lite = Safe.getBoolean(data.prefs, "lite", false);
        theme = oldTheme = Safe.getInt(data.prefs, "theme", THEME_GRADIENT, 0, THEME_GRADIENT);
        if (theme != THEME_GRADIENT) art.preload(theme);
        setContentDescription("Lume TV. Todos os apps");
    }

    static long now() {
        return SystemClock.uptimeMillis();
    }

    // ---- Ciclo de vida -------------------------------------------------------

    void resume() {
        active = true;
        animations = SdkCalls.animations();
        if (start == 0) start = now();
        else resumeTime = now();
        removeCallbacks(ticker);
        centerPanel.resume();
        media.start();
        ticker.run();
        requestFocus();
        describe();
        invalidate();
    }

    void pause() {
        active = false;
        centerPanel.pause();
        media.stop();
        release();
        removeCallbacks(ticker);
    }

    void close() {
        media.close();
    }

    /** Volta para a tela inicial a partir do player interno ou de um app. */
    void home() {
        centerPanel.wake();
        editing = false;
        fromPanel = MAIN;
        panel(MAIN);
        zone = Z_DOCK;
        prevCol = lastDock;
        lastDock = 0;
        col = 0;
        select();
    }

    /** Volta do player de música sem perder a sessão de áudio. */
    void homeFromMusic() {
        controls.leave();
        editing = false;
        if (mode != MAIN) panel(MAIN);
        zone = Z_DOCK;
        col = lastDock;
        select();
    }

    /** Nome falado do controle focado em "Tocando agora". */
    void describeMusic() {
        describe();
    }

    void release() {
        held = false;
        touching = false;
        removeCallbacks(hold);
    }

    void artChanged() {
        if (art.backgrounds[theme] != null && wallStart == 0) wallStart = now();
        invalidate();
    }

    void dataChanged() {
        cardShades.clear();
        if (mode == STORE) store.refreshInstalled();
        if (mode == APPS) {
            int total = data.grid.size();
            row = Math.max(0, Math.min(row, Math.max(0, (total - 1) / 6)));
            col = Math.max(0, Math.min(col, Math.max(0, Math.min(5, total - 1 - row * 6))));
            if (total == 0) {
                editing = false;
                panel(MAIN);
            }
        }
        if (mode == FIND) filter();
        if (mode == RECENTS) option = Math.min(option, Math.max(0, data.recent.size() - 1));
        if (mode == PIN && pinned != null && !data.lookup.containsKey(pinned.id)) panel(MAIN);
        describe();
        invalidate();
    }

    void mediaChanged() {
        describe();
        invalidate();
    }

    /** Hora, rede e armazenamento: leituras reais, no máximo a cada 15 s. */
    void readState() {
        long t = System.currentTimeMillis();
        if (stateRead != 0 && t - stateRead < 15000) return;
        stateRead = t;
        try {
            netLabel = host.network();
            wifiStrength = "Sem conexão".equals(netLabel) ? 0f : 1f;
        } catch (Throwable e) {
            netLabel = "Wi-Fi";
            wifiStrength = 1f;
        }
        try {
            StatFs fs = new StatFs(Environment.getDataDirectory().getPath());
            long block = fs.getBlockSizeLong();
            long total = fs.getBlockCountLong() * block;
            long free = fs.getAvailableBlocksLong() * block;
            if (total > 0) {
                storageUsed = 1f - free / (float) total;
                storageLabel = Math.round(storageUsed * 100) + "%";
            }
        } catch (Throwable e) {
            storageUsed = 0f;
            storageLabel = "";
        }
    }

    // ---- Estado publicado para os painéis -----------------------------------

    Catalog.Item current() {
        if (mode == APPS) {
            int index = Math.max(0, Math.min(data.grid.size() - 1, row * 6 + col));
            if (index >= 0 && index < data.grid.size()) {
                Catalog.Item it = data.grid.get(index);
                if (it != null) return it;
            }
        }
        int c = Math.max(0, Math.min(5, zone == Z_DOCK ? col : lastDock));
        Catalog.Item it = data.dock[c];
        return it != null ? it : data.builtins[0];
    }

    float progress(long t, long since, int ms) {
        if (!animations || since == 0) return 1;
        return clip((t - since) / (ms * (lite ? .57f : 1)));
    }

    static float ease(float f) {
        float t = 1 - f;
        return 1 - t * t * t;
    }

    static float smooth(float f) {
        return f * f * (3 - 2 * f);
    }

    float pop(float f) {
        if (f >= 1) return 1;
        if (lite) return ease(f);
        // mesma mola do desenho anterior, normalizada em ~0,6 s
        return 1 - (float) (Math.exp(-7.5 * f) * (Math.cos(10.0 * f) + .75 * Math.sin(10.0 * f)));
    }

    static String fmtTime(int s) {
        if (s < 0) s = 0;
        return (s / 60) + (s % 60 < 10 ? ":0" : ":") + (s % 60);
    }

    boolean nowVisible() {
        return media.now() != null;
    }

    int watchCount() {
        return media.watching().size();
    }

    int nowOptions() {
        if (nowVisible()) return 4;
        return media.granted() ? 0 : 1;
    }

    // ---- Foco ----------------------------------------------------------------

    void select() {
        selection = now();
        describe();
        invalidate();
    }

    void focusZone(int z, int index) {
        if (zone == Z_DOCK) lastDock = col;
        zone = z;
        col = index;
        if (z == Z_NOW && nowOptions() == 4) {
            controls.enter();
            controls.option = Math.max(NowControls.PREV,
                    Math.min(NowControls.OPEN, index < 0 ? NowControls.PLAY : index));
            col = controls.option;
        } else {
            controls.leave();
        }
        if (z == Z_WATCH) keepWatchVisible();
        select();
    }

    void setControl(int option) {
        controls.option = Math.max(NowControls.PREV, Math.min(NowControls.OPEN, option));
        col = controls.option;
        describe();
        invalidate();
    }

    /** Garante que o card focado de "Continuar assistindo" esteja dentro da faixa visível. */
    void keepWatchVisible() {
        int n = watchCount();
        if (n == 0) return;
        col = Math.max(0, Math.min(n - 1, col));
        int visible = 3;
        int next = watchOffset;
        if (col < watchOffset) next = col;
        else if (col > watchOffset + visible - 1) next = col - visible + 1;
        next = Math.max(0, Math.min(next, Math.max(0, n - visible)));
        if (next != watchOffset) {
            watchFrom = watchOffset;
            watchTo = next;
            watchOffset = next;
            watchStart = now();
        }
    }

    int nearestDockCol(float x) {
        int best = 0;
        float distance = Float.MAX_VALUE;
        for (int i = 0; i < 6; i++) {
            float cx = CARD_X0 + i * CARD_STEP + CARD_W / 2;
            float d = Math.abs(cx - x);
            if (d < distance) {
                distance = d;
                best = i;
            }
        }
        return best;
    }

    void gridGo(int r, int k) {
        int total = data.grid.size();
        if (total <= 0) return;
        int rows = (total + 5) / 6;
        r = Math.max(0, Math.min(rows - 1, r));
        int inRow = Math.min(6, total - r * 6);
        k = Math.max(0, Math.min(inRow - 1, k));
        row = r;
        col = k;
        float target = GRID_Y + row * GRID_DY - 172;
        target = Math.max(0, target);
        if (target != scroll) {
            scroll = target;
            scrollStart = now();
        }
        select();
    }

    String watchTitle(int index) {
        List<NowPlaying.Track> list = media.watching();
        if (index < 0 || index >= list.size()) return "";
        NowPlaying.Track track = list.get(index);
        return track.title == null || track.title.isEmpty() ? track.app : track.title;
    }

    void describe() {
        try {
            String text;
            switch (zone) {
                case Z_PILLS:
                    text = PILL_NAMES[Math.max(0, Math.min(2, col))];
                    break;
                case Z_STATE:
                    text =
                            col == 0
                                    ? "Hora " + time
                                    : col == 1 ? "Wi-Fi: " + netLabel : "Armazenamento usado: "
                                            + (storageLabel.isEmpty() ? "indisponível" : storageLabel);
                    break;
                case Z_NOW:
                    if (!nowVisible())
                        text = "Permitir acesso a notificações";
                    else
                        text =
                                controls.option == NowControls.PREV
                                        ? "Anterior"
                                        : controls.option == NowControls.NEXT
                                                ? "Próxima"
                                                : controls.option == NowControls.OPEN
                                                        ? "Ouvir"
                                                        : media.now().playing ? "Pausar" : "Reproduzir";
                    break;
                case Z_WATCH:
                    text = watchTitle(col);
                    break;
                default:
                    Catalog.Item it = current();
                    text = it == null ? "" : it.name;
            }
            setContentDescription(text);
        } catch (Throwable e) {
            Safe.log(host, "describe", e);
        }
    }

    // ---- Movimento -----------------------------------------------------------

    void move(int dx, int dy) {
        if (centerPanel.sleeping()) {
            centerPanel.wake();
            return;
        }
        if (mode == CONTROLS) {
            centerPanel.move(dx, dy);
            return;
        }
        if (mode == STORE) {
            store.move(dx, dy);
            return;
        }
        if (mode == TIME) {
            panel(MAIN);
            return;
        }
        if (mode == FIND) {
            findMove(dx, dy);
            return;
        }
        if (mode == RECENTS) {
            if (dy > 0) {
                panel(MAIN);
                return;
            }
            focusOption(Math.max(0, Math.min(count() - 1, option + dx)));
            return;
        }
        if (mode == APPS) {
            gridMove(dx, dy);
            return;
        }
        if (mode != MAIN) {
            // THEMES e PIN: lista vertical à direita; ← volta.
            if (dx < 0) {
                back();
                return;
            }
            focusOption(Math.max(0, Math.min(count() - 1, option + dy)));
            return;
        }
        mainMove(dx, dy);
    }

    void mainMove(int dx, int dy) {
        boolean hasNow = nowOptions() > 0, hasWatch = watchCount() > 0;
        switch (zone) {
            case Z_PILLS:
                if (dx > 0) {
                    if (col < 2) {
                        col++;
                        select();
                    } else {
                        focusZone(Z_STATE, 0);
                    }
                } else if (dx < 0) {
                    if (col > 0) {
                        col--;
                        select();
                    }
                } else if (dy > 0) {
                    if (hasNow) focusZone(Z_NOW, NowControls.PLAY);
                    else if (hasWatch) focusZone(Z_WATCH, 0);
                    else focusZone(Z_DOCK, lastDock);
                }
                break;
            case Z_STATE:
                if (dx < 0) {
                    if (col > 0) {
                        col--;
                        select();
                    } else {
                        focusZone(Z_PILLS, 2);
                    }
                } else if (dx > 0) {
                    if (col < 2) {
                        col++;
                        select();
                    }
                } else if (dy > 0) {
                    if (hasWatch) focusZone(Z_WATCH, 0);
                    else if (hasNow) focusZone(Z_NOW, NowControls.PLAY);
                    else focusZone(Z_DOCK, lastDock);
                }
                break;
            case Z_NOW:
                if (dy > 0) {
                    focusZone(Z_DOCK, lastDock);
                } else if (dy < 0) {
                    focusZone(Z_PILLS, 2);
                } else if (dy == 0 && dx != 0) {
                    if (!nowVisible()) {
                        break;
                    }
                    int next = controls.option + dx;
                    if (next > NowControls.OPEN) {
                        if (hasWatch) focusZone(Z_WATCH, 0);
                    } else if (next >= NowControls.PREV) {
                        setControl(next);
                    }
                }
                break;
            case Z_WATCH:
                if (dy > 0) {
                    focusZone(Z_DOCK, nearestDockCol(WATCH_X + col * (WATCH_W + WATCH_GAP)
                            + WATCH_W / 2 - watchShift * (WATCH_W + WATCH_GAP)));
                } else if (dy < 0) {
                    focusZone(Z_STATE, 1);
                } else if (dx < 0) {
                    if (col > 0) {
                        col--;
                        keepWatchVisible();
                        select();
                    } else if (hasNow) {
                        focusZone(Z_NOW, NowControls.OPEN);
                    }
                } else if (dx > 0) {
                    if (col < watchCount() - 1) {
                        col++;
                        keepWatchVisible();
                        select();
                    }
                }
                break;
            case Z_DOCK:
                if (dx != 0) {
                    int next = col + dx;
                    if (next < 0) {
                        if (col == 0) panel(STORE);
                    } else if (next < 6) {
                        prevCol = col;
                        col = next;
                        lastDock = col;
                        select();
                    }
                } else if (dy < 0) {
                    float cx = CARD_X0 + col * CARD_STEP + CARD_W / 2;
                    if (hasWatch && cx >= WATCH_X - 40) {
                        int index = Math.round((cx - WATCH_X) / (WATCH_W + WATCH_GAP)) + watchOffset;
                        focusZone(Z_WATCH, Math.max(0, Math.min(watchCount() - 1, index)));
                    } else if (hasNow) {
                        focusZone(Z_NOW, NowControls.PLAY);
                    } else {
                        focusZone(Z_PILLS, Math.min(2, Math.max(0, col / 2)));
                    }
                }
                break;
            default:
                break;
        }
    }

    void gridMove(int dx, int dy) {
        if (data.grid.isEmpty()) return;
        int rows = (data.grid.size() + 5) / 6;
        if (dy > 0 && row == rows - 1) return;
        if (dy < 0 && row == 0) {
            if (editing) {
                editing = false;
                panel(MAIN);
            }
            return;
        }
        if (dx > 0 && col == 5) return;
        if (dx < 0 && col == 0) {
            if (editing) {
                editing = false;
                panel(MAIN);
            }
            return;
        }
        gridGo(row + dy, col + dx);
    }

    void findMove(int dx, int dy) {
        startKeyMove();
        if (resultFocus) {
            if (dx < 0) resultFocus = false;
            else resultIndex = Math.max(0, Math.min(matches.size() - 1, resultIndex + dy));
        } else {
            int k = keyIndex, ky = k / 6, kx = k % 6;
            if (dx > 0 && kx == (ky == 6 ? 2 : 5)) resultFocus = !matches.isEmpty();
            else if (dx != 0) keyIndex += Math.max(-kx, Math.min(dx, (ky == 6 ? 2 : 5) - kx));
            else if (dy > 0 && ky == 5) keyIndex = 36 + kx / 2;
            else if (dy < 0 && ky == 6) keyIndex = 30 + kx * 2;
            else if (ky < 6 && ky + dy >= 0) keyIndex += dy * 6;
        }
        invalidate();
    }

    void startKeyMove() {
        oldKey = keyIndex;
        oldResult = resultIndex;
        oldResultFocus = resultFocus;
        keyTime = now();
    }

    void focusOption(int pos) {
        if (pos == option) return;
        previousOption = option;
        option = pos;
        optionStart = now();
        describe();
        invalidate();
    }

    // ---- Painéis -------------------------------------------------------------

    void panel(int p) {
        controls.leave();
        release();
        startOverlay = overlayAmount;
        popup = now();
        if (p != MAIN) displayed = p;
        boolean returning =
                p == CONTROLS && fromPanel == CONTROLS && (mode == THEMES || mode == FIND);
        mode = p;
        if (p == MAIN || p == CONTROLS) fromPanel = MAIN;
        if (p != MAIN) previousOption = option = p == THEMES ? theme : 0;
        optionStart = 0;
        if (p == CONTROLS) centerPanel.open(returning);
        if (p == STORE) store.open();
        if (p == THEMES) art.previews();
        else art.releasePreviews();
        if (p == FIND) {
            keyTime = 0;
            keyIndex = 0;
            resultFocus = false;
            query = "";
            filter();
        }
        if (p == APPS) {
            row = 0;
            col = 0;
            scroll = 0;
            scrollStart = 0;
        }
        if (p == MAIN) {
            zone = Z_DOCK;
            col = lastDock;
        }
        describe();
        invalidate();
    }

    void edit() {
        editing = true;
        panel(APPS);
        gridGo(0, 0);
        setContentDescription("Escolha um app para o Dock");
        invalidate();
    }

    void chooseSlot(Catalog.Item item) {
        if (item == null || item.type == Catalog.ALL) return;
        pinned = item;
        panel(PIN);
        for (int i = 1; i <= 5; i++)
            if (data.dock[i] != null && item.id.equals(data.dock[i].id)) option = i - 1;
        previousOption = option;
    }

    void changeTheme(int k) {
        if (k == theme) return;
        if (art.backgrounds[theme] != null) oldTheme = theme;
        theme = k;
        if (k != THEME_GRADIENT) art.preload(k);
        wallStart = art.backgrounds[k] != null ? now() : 0;
        data.prefs.edit().putInt("theme", theme).apply();
        invalidate();
    }

    String themeName(int index) {
        if (index == THEME_GRADIENT) return "Azul Lume";
        if (index >= 0 && index < Catalog.SKYNAMES.length) return Catalog.SKYNAMES[index];
        return "Azul Lume";
    }

    boolean back() {
        if (centerPanel.sleeping()) {
            centerPanel.wake();
            return true;
        }
        if (mode == CONTROLS && centerPanel.back()) return true;
        if (mode == STORE && store.back()) return true;
        if (mode != MAIN) {
            if (editing) editing = false;
            if ((mode == THEMES || mode == FIND) && fromPanel == CONTROLS) panel(CONTROLS);
            else panel(MAIN);
            return true;
        }
        if (zone != Z_DOCK) {
            focusZone(Z_DOCK, lastDock);
            return true;
        }
        if (col != 0) {
            prevCol = col;
            col = 0;
            lastDock = 0;
            select();
            return true;
        }
        return false;
    }

    // ---- Ações ---------------------------------------------------------------

    void pillAction(int index) {
        if (index == 0) panel(STORE);
        else if (index == 1) panel(APPS);
        else {
            focusZone(Z_DOCK, lastDock);
            host.settings(0);
        }
    }

    void action(Catalog.Item it) {
        if (it == null) return;
        if (it.type != Catalog.APP) {
            switch (it.type) {
                case Catalog.ALL:
                    panel(APPS);
                    return;
                case Catalog.HISTORY:
                    panel(RECENTS);
                    return;
                case Catalog.WALL:
                    fromPanel = MAIN;
                    panel(THEMES);
                    return;
                case Catalog.CLOCK:
                    panel(TIME);
                    return;
                case Catalog.SEARCH:
                    panel(FIND);
                    return;
                case Catalog.PANEL:
                    panel(CONTROLS);
                    return;
                case Catalog.STORE:
                    panel(STORE);
                    return;
                case Catalog.MUSIC:
                    if (host.music != null) host.music.show();
                    return;
                default:
                    break;
            }
        }
        float x, y, w, h;
        if (mode == APPS) {
            x = GRID_X + col * GRID_DX;
            y = GRID_Y + row * GRID_DY - scroll;
            w = GRID_W;
            h = GRID_H;
        } else {
            x = CARD_X0 + col * CARD_STEP;
            y = CARD_Y;
            w = CARD_W;
            h = CARD_H;
        }
        host.open(
                it,
                Math.round(offsetX + x * sx),
                Math.round(offsetY + y * sy),
                Math.round(w * sx),
                Math.round(h * sy));
    }

    void openTrack(NowPlaying.Track track) {
        if (track == null) return;
        if (!track.system) {
            if (host.music != null) host.music.openPlayer();
            return;
        }
        try {
            Intent launch = host.getPackageManager().getLaunchIntentForPackage(track.pkg);
            if (launch != null) {
                launch.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
                host.startActivity(launch);
                return;
            }
        } catch (Throwable e) {
            Safe.log(host, "open-track", e);
        }
        host.show("Não foi possível abrir " + track.app);
    }

    void confirm() {
        if (centerPanel.sleeping()) {
            centerPanel.wake();
            return;
        }
        switch (mode) {
            case MAIN:
                switch (zone) {
                    case Z_PILLS:
                        pillAction(col);
                        break;
                    case Z_NOW:
                        if (!nowVisible()) {
                            NowPlaying.request(host);
                            break;
                        }
                        if (controls.option == NowControls.OPEN) media.open();
                        else media.command(
                                controls.option == NowControls.PREV
                                        ? NowPlaying.PREV
                                        : controls.option == NowControls.NEXT
                                                ? NowPlaying.NEXT
                                                : NowPlaying.TOGGLE);
                        invalidate();
                        break;
                    case Z_WATCH:
                        if (col >= 0 && col < watchCount())
                            openTrack(media.watching().get(col));
                        break;
                    case Z_DOCK:
                        action(current());
                        break;
                    default:
                        break;
                }
                break;
            case APPS:
                if (editing) chooseSlot(current());
                else action(current());
                break;
            case CONTROLS:
                centerPanel.confirm();
                break;
            case THEMES:
                changeTheme(option);
                panel(fromPanel == CONTROLS ? CONTROLS : MAIN);
                break;
            case PIN:
                int dest = option + 1;
                data.pin(pinned, dest);
                editing = false;
                panel(MAIN);
                prevCol = lastDock;
                lastDock = dest;
                col = dest;
                select();
                break;
            case TIME:
                panel(MAIN);
                break;
            case FIND:
                if (resultFocus) {
                    if (!matches.isEmpty()) action(matches.get(resultIndex));
                } else if (keyIndex == 38) {
                    query = "";
                    filter();
                } else if (keyIndex == 37) {
                    erase();
                } else if (query.length() < 26) {
                    query += keyIndex == 36 ? " " : KEYS.substring(keyIndex, keyIndex + 1);
                    filter();
                }
                break;
            case STORE:
                store.confirm();
                break;
            case RECENTS:
                if (data.recent.isEmpty()) {
                    panel(MAIN);
                    panel(APPS);
                } else {
                    action(data.recent.get(option));
                }
                break;
            default:
                break;
        }
    }

    void filter() {
        matches.clear();
        for (Catalog.Item it : data.grid)
            if (it.type == Catalog.APP && it.query.contains(query.trim())) matches.add(it);
        resultIndex = 0;
        if (matches.isEmpty()) resultFocus = false;
        invalidate();
    }

    void erase() {
        if (query.length() > 0) query = query.substring(0, query.length() - 1);
        filter();
    }

    int count() {
        return mode == PIN ? 5 : mode == THEMES ? THEME_GRADIENT + 1
                : mode == RECENTS ? data.recent.size() : 6;
    }

    void press() {
        held = true;
        confirmed = false;
        pressTime = now();
        removeCallbacks(hold);
        if (mode == MAIN && zone == Z_DOCK) postDelayed(hold, 490);
        invalidate();
    }

    boolean volumeKey(int code) {
        try {
            android.media.AudioManager am = centerPanel.audio;
            if (am.isVolumeFixed()) return false;
            int max = Math.max(1, am.getStreamMaxVolume(android.media.AudioManager.STREAM_MUSIC));
            int cur = am.getStreamVolume(android.media.AudioManager.STREAM_MUSIC);
            if (cur > 0) lastVolume = cur;
            int next =
                    code == KEYCODE_VOLUME_MUTE
                            ? (cur == 0 ? Math.min(lastVolume, max) : 0)
                            : Math.max(
                                    0,
                                    Math.min(
                                            max,
                                            cur
                                                    + (code == KEYCODE_VOLUME_UP ? 1 : -1)));
            am.setStreamVolume(android.media.AudioManager.STREAM_MUSIC, next, 0);
            host.volume.showLevel(next / (float) max);
            return true;
        } catch (RuntimeException ignored) {
            return false;
        }
    }

    private int lastVolume = 1;

    // ---- Teclado e controle remoto ------------------------------------------

    boolean key(KeyEvent event) {
        if (event.getAction() == KeyEvent.ACTION_DOWN) centerPanel.activity();
        if (centerPanel.intercept(event)) return true;
        int code = event.getKeyCode();
        boolean down = event.getAction() == KeyEvent.ACTION_DOWN;
        if ((code == KEYCODE_VOLUME_UP || code == KEYCODE_VOLUME_DOWN || code == KEYCODE_VOLUME_MUTE)
                && !centerPanel.sleeping()) {
            if (down) {
                if (code == KEYCODE_VOLUME_MUTE && event.getRepeatCount() > 0) return true;
                if (volumeKey(code)) return true;
            } else {
                return true;
            }
        }
        if (media.now() != null && media.mediaKey(event)) return true;
        if (code == KEYCODE_BACK || code == KEYCODE_BUTTON_B || code == KEYCODE_ESCAPE) {
            if (!down && !event.isCanceled()) host.onBackPressed();
            return true;
        }
        if (code == KEYCODE_MENU || code == KEYCODE_SETTINGS || code == KEYCODE_BUTTON_Y) {
            if (down && event.getRepeatCount() == 0) {
                if (mode == MAIN) panel(CONTROLS);
                else if (mode == CONTROLS) panel(MAIN);
                else back();
            }
            return true;
        }
        if (code == KEYCODE_DPAD_CENTER
                || code == KEYCODE_ENTER
                || code == KEYCODE_NUMPAD_ENTER
                || code == KEYCODE_BUTTON_A
                || (code == KEYCODE_SPACE && mode != FIND)) {
            if (down) {
                if (event.getRepeatCount() == 0) press();
                else if (event.isLongPress() || event.getEventTime() - event.getDownTime() >= 490)
                    hold.run();
            } else {
                if (!event.isCanceled() && event.getEventTime() - event.getDownTime() >= 490)
                    hold.run();
                boolean fire = held && !confirmed && !event.isCanceled();
                release();
                if (fire) confirm();
                invalidate();
            }
            return true;
        }
        if (code == KEYCODE_DPAD_UP
                || code == KEYCODE_DPAD_DOWN
                || code == KEYCODE_DPAD_LEFT
                || code == KEYCODE_DPAD_RIGHT) {
            if (down && !held) {
                int dx = code == KEYCODE_DPAD_LEFT ? -1 : code == KEYCODE_DPAD_RIGHT ? 1 : 0;
                int dy = code == KEYCODE_DPAD_UP ? -1 : code == KEYCODE_DPAD_DOWN ? 1 : 0;
                move(dx, dy);
                playSoundEffect(
                        SoundEffectConstants.getContantForFocusDirection(
                                dy < 0
                                        ? FOCUS_UP
                                        : dy > 0
                                                ? FOCUS_DOWN
                                                : dx < 0 ? FOCUS_LEFT : FOCUS_RIGHT));
            }
            return true;
        }
        if (mode == FIND && down) {
            if (code == KEYCODE_DEL) {
                erase();
                return true;
            }
            int value = event.getUnicodeChar();
            if (value != 0 && query.length() < 26
                    && (Character.isLetterOrDigit(value) || value == 32)) {
                query += Catalog.clean(String.valueOf((char) value));
                filter();
                return true;
            }
        }
        return false;
    }

    // ---- Ponteiro ------------------------------------------------------------

    /** Um clique do mouse percorre a mesma hit-test do controle remoto. */
    boolean point(float x, float y, boolean click) {
        if (centerPanel.sleeping()) return false;
        if (mode == CONTROLS) return centerPanel.point(x, y, click);
        if (mode == STORE) return store.point(x, y, click);
        if (mode == TIME) {
            if (click) panel(MAIN);
            return true;
        }
        if (mode == FIND) return findPoint(x, y, click);
        if (mode == RECENTS) return recentPoint(x, y, click);
        if (mode == APPS) return gridPoint(x, y, click);
        if (mode != MAIN) return menuPoint(x, y, click);

        // pílulas
        for (int i = 0; i < 3; i++) {
            if (inside(x, y, PILL_X[i], PILL_Y, PILL_W[i], PILL_H)) {
                if (zone != Z_PILLS || col != i) focusZone(Z_PILLS, i);
                if (click) pillAction(i);
                return true;
            }
        }
        // relógio, Wi-Fi e armazenamento
        if (y >= 20 && y <= 92) {
            if (x > CLOCK_RIGHT - 190 && x < CLOCK_RIGHT) {
                if (zone != Z_STATE || col != 0) focusZone(Z_STATE, 0);
                return true;
            }
            for (int i = 0; i < 2; i++) {
                float cx = i == 0 ? DISK_WIFI : DISK_STORAGE;
                float dx = x - cx, dy = y - DISK_Y;
                if (dx * dx + dy * dy <= (DISK_R + 8) * (DISK_R + 8)) {
                    if (zone != Z_STATE || col != i + 1) focusZone(Z_STATE, i + 1);
                    return true;
                }
            }
        }
        // transporte e pílula Ouvir
        if (nowOptions() > 0 && y > COVER_Y - 30 && y < COVER_Y + COVER_S + 24) {
            int option = NowControls.at(x, y);
            if (option >= 0 && nowVisible()) {
                if (zone != Z_NOW || controls.option != option) {
                    focusZone(Z_NOW, NowControls.PLAY);
                    setControl(option);
                }
                if (click) confirm();
                return true;
            }
            if (!nowVisible() && media.granted() == false
                    && inside(x, y, NOW_TEXT, SUB_Y + 26, 168, 44)) {
                focusZone(Z_NOW, 0);
                if (click) NowPlaying.request(host);
                return true;
            }
        }
        // cards de "Continuar assistindo"
        if (watchCount() > 0 && y >= WATCH_Y - 8 && y <= WATCH_Y + WATCH_H + 56) {
            float shift = watchShiftValue();
            for (int i = watchOffset; i < watchCount(); i++) {
                float left = WATCH_X + (i - shift) * (WATCH_W + WATCH_GAP);
                if (x >= left && x <= left + WATCH_W) {
                    if (zone != Z_WATCH || col != i) focusZone(Z_WATCH, i);
                    if (click) openTrack(media.watching().get(i));
                    return true;
                }
                if (left > 1280) break;
            }
        }
        // cards de favoritos
        if (y >= DOCK_Y - 12 && y <= DOCK_Y + DOCK_H + 20) {
            int index = Math.round((x - (CARD_X0 + CARD_W / 2)) / CARD_STEP);
            if (index >= 0 && index < 6) {
                float cx = CARD_X0 + index * CARD_STEP;
                if (x >= cx - 8 && x <= cx + CARD_W + 8) {
                    if (zone != Z_DOCK || col != index) {
                        if (zone == Z_DOCK) prevCol = col;
                        zone = Z_DOCK;
                        col = index;
                        lastDock = index;
                        select();
                    }
                    if (click) action(current());
                    return true;
                }
            }
        }
        if (click && (x < 32 || x > 1248 || y < 20 || y > 700)) return false;
        return false;
    }

    static boolean inside(float x, float y, float left, float top, float w, float h) {
        return x >= left && x <= left + w && y >= top && y <= top + h;
    }

    boolean gridPoint(float x, float y, boolean click) {
        int column = Math.round((x - GRID_X - GRID_W / 2) / GRID_DX);
        int line = Math.round((y + scroll - GRID_Y - GRID_H / 2) / GRID_DY);
        if (column >= 0 && column < 6 && line >= 0) {
            int index = line * 6 + column;
            if (index < data.grid.size()) {
                float cx = GRID_X + column * GRID_DX, cy = GRID_Y + line * GRID_DY - scroll;
                if (inside(x, y, cx - 8, cy - 10, GRID_W + 16, GRID_H + 20)) {
                    if (row != line || col != column) gridGo(line, column);
                    if (click) confirm();
                    return true;
                }
            }
        }
        if (click) {
            if (editing) {
                editing = false;
                panel(MAIN);
            } else {
                panel(MAIN);
            }
        }
        return false;
    }

    boolean menuPoint(float x, float y, boolean click) {
        float top = menuTop(), step = menuStep();
        if (x > 820 && x < 1216 && y >= top && y < top + count() * step) {
            focusOption((int) ((y - top) / step));
            if (click) confirm();
            return true;
        }
        if (click && (x < 798 || x > 1240 || y < 46 || y > 674)) back();
        return false;
    }

    boolean recentPoint(float x, float y, boolean click) {
        if (data.recent.isEmpty()) {
            if (click) {
                if (y > 300 && y < 390) confirm();
                else back();
            }
            return true;
        }
        int n = data.recent.size();
        float index = (x - 640) / 194 + (n - 1) * .5f;
        if (y > 172 && y < 356 && index >= -.5f && index < n - .5f) {
            focusOption(Math.round(index));
            if (click) confirm();
            return true;
        }
        if (click) back();
        return false;
    }

    boolean findPoint(float x, float y, boolean click) {
        if (x >= 207 && x < 687 && y >= 180 && y < 607) {
            int ky = (int) ((y - 180) / 61);
            int kx = (int) ((x - 207) / (ky == 6 ? 160 : 80));
            int next = Math.min(38, ky * 6 + kx);
            if (resultFocus || next != keyIndex) startKeyMove();
            keyIndex = next;
            resultFocus = false;
        } else if (x >= 725 && x < 1080 && y >= 172 && y < 606 && !matches.isEmpty()) {
            int next = Math.min(matches.size() - 1, resultTop() + (int) ((y - 172) / 72));
            if (!resultFocus || next != resultIndex) startKeyMove();
            resultIndex = next;
            resultFocus = true;
        } else {
            if (click && (x < 162 || x > 1118 || y < 58 || y > 662)) back();
            return false;
        }
        if (click) confirm();
        invalidate();
        return true;
    }

    @Override
    public boolean onTouchEvent(MotionEvent e) {
        if (e.getActionMasked() == MotionEvent.ACTION_DOWN) centerPanel.activity();
        if (centerPanel.touchWake(e.getActionMasked())) return true;
        float x = (e.getX() - offsetX) / sx, y = (e.getY() - offsetY) / sy;
        switch (e.getActionMasked()) {
            case MotionEvent.ACTION_DOWN:
                touching = true;
                swiped = false;
                confirmed = false;
                touchX = x;
                touchY = y;
                if (point(x, y, false) && mode == MAIN) press();
                break;
            case MotionEvent.ACTION_MOVE:
                if (!touching || confirmed || swiped) break;
                float dx = x - touchX, dy = y - touchY;
                if (Math.max(Math.abs(dx), Math.abs(dy)) > 48) {
                    swiped = true;
                    release();
                    if (Math.abs(dy) > Math.abs(dx)) move(0, dy < 0 ? 1 : -1);
                    else move(dx < 0 ? 1 : -1, 0);
                }
                break;
            case MotionEvent.ACTION_UP:
                boolean fire = touching && !swiped && !confirmed;
                release();
                if (fire) point(x, y, true);
                invalidate();
                break;
            case MotionEvent.ACTION_CANCEL:
                release();
                invalidate();
                break;
            default:
                break;
        }
        return true;
    }

    @Override
    public boolean onGenericMotionEvent(MotionEvent e) {
        if (e.getAction() == MotionEvent.ACTION_SCROLL) {
            centerPanel.activity();
            move(0, e.getAxisValue(MotionEvent.AXIS_VSCROLL) < 0 ? 1 : -1);
            return true;
        }
        return super.onGenericMotionEvent(e);
    }

    @Override
    public boolean onHoverEvent(MotionEvent e) {
        if (e.getAction() == MotionEvent.ACTION_HOVER_MOVE) centerPanel.activity();
        if (e.getAction() == MotionEvent.ACTION_HOVER_MOVE && !held)
            point((e.getX() - offsetX) / sx, (e.getY() - offsetY) / sy, false);
        return true;
    }

    // ---- Desenho -------------------------------------------------------------

    private boolean drawFailed;
    private String drawError = "";
    private final Paint errorPaint = new Paint(Paint.ANTI_ALIAS_FLAG);

    @Override
    protected void onDraw(Canvas canvas) {
        if (drawFailed) {
            canvas.drawColor(0xff0a4fe0);
            Paint p = errorPaint;
            p.setColor(0xffffffff);
            p.setTextSize(Math.max(20f, getHeight() / 28f));
            p.setTextAlign(Paint.Align.CENTER);
            canvas.drawText("Lume TV — erro ao desenhar", getWidth() / 2f, getHeight() / 2f - 40, p);
            p.setTextSize(Math.max(16f, getHeight() / 36f));
            String[] lines = drawError.split("\n");
            for (int i = 0; i < lines.length; i++)
                canvas.drawText(
                        lines[i],
                        getWidth() / 2f,
                        getHeight() / 2f + 20 + i * getHeight() / 24f,
                        p);
            canvas.drawText(
                    "Fotografe a mensagem se o problema se repetir.",
                    getWidth() / 2f,
                    getHeight() / 2f + 20 + lines.length * getHeight() / 24f + 30,
                    p);
            return;
        }
        try {
            super.onDraw(canvas);
            drawFrame(canvas);
        } catch (Throwable e) {
            drawFailed = true;
            drawError = Safe.describe(e);
            Safe.log(host, "onDraw", e);
            post(
                    () -> {
                        if (!host.isDestroyed()) host.showError(e);
                    });
            c = null;
            invalidate();
        }
    }

    float watchShiftValue() {
        if (watchFrom == watchShift) return watchShift;
        float t = progress(now(), watchStart, 260);
        watchShift = watchFrom + (watchTo - watchFrom) * ease(t);
        if (t >= 1) watchFrom = watchTo = Math.round(watchShift);
        return watchShift;
    }

    private void drawFrame(Canvas canvas) {
        c = canvas;
        sx = sy = Math.min(getWidth() / 1280f, getHeight() / 720f);
        offsetX = (getWidth() - 1280 * sx) * .5f;
        offsetY = (getHeight() - 720 * sy) * .5f;
        c.save();
        c.translate(offsetX, offsetY);
        c.scale(sx, sy);
        long t = now();
        if (centerPanel.sleeping()) {
            centerPanel.drawSaver(t, 1f);
            c.restore();
            c = null;
            return;
        }
        float load = progress(t, start, 560),
                focus = progress(t, selection, 335),
                panelT = progress(t, popup, 310),
                appear = progress(t, resumeTime, 300),
                wall = progress(t, wallStart, 470),
                choice = progress(t, optionStart, 190),
                lift = progress(t, pressTime, 115);
        overlayAmount = startOverlay + ((mode == MAIN ? 0 : 1) - startOverlay) * ease(panelT);
        watchShiftValue();

        // 1. fundo
        backgroundImage(wall);
        // 2. conteúdo
        drawContent(t, load, focus, appear, lift);
        // 3. telas sobrepostas
        if (overlayAmount > .001f) {
            float p = overlayAmount;
            if (displayed == CONTROLS) {
                centerPanel.draw(p, t, lift);
            } else if (displayed == STORE) {
                color(fade(0x6b04122f, p));
                c.drawRect(0, 0, 1280, 720, paint);
                store.draw(p, t);
            } else {
                color(fade(0x8f03102c, p));
                c.drawRect(0, 0, 1280, 720, paint);
                if (displayed == TIME) {
                    label(time, 640, 320, 176, thin, fade(WHITE, p), 0, 0);
                    label(date, 640, 448, 32, normal, fade(INK_SOFT, p), 0, 0);
                } else if (displayed == RECENTS) {
                    recent(p);
                } else if (displayed == FIND) {
                    search(p);
                } else if (displayed == APPS) {
                    grid(p);
                } else {
                    menu(p, choice);
                }
            }
        }
        if (centerPanel.wakeFade(t) > 0) centerPanel.drawSaver(t, centerPanel.wakeFade(t));
        c.restore();
        c = null;
        if (active
                && (centerPanel.wakeFade(t) > 0
                        || centerPanel.animating(t)
                        || progress(t, switchTime, 220) < 1
                        || progress(t, keyTime, 160) < 1
                        || load < 1
                        || focus < 1
                        || wall < 1
                        || panelT < 1
                        || appear < 1
                        || choice < 1
                        || watchFrom != watchTo
                        || held && lift < 1
                        || mode == STORE && store.animating(t))) postInvalidateOnAnimation();
    }

    /**
     * Fundo: gradiente azul + ondas à direita. Se o usuário escolher um papel de parede da galeria,
     * ele entra por cima do gradiente; sem papel de parede, só o gradiente aparece.
     */
    void backgroundImage(float wall) {
        background(1);
        int index = theme;
        if (index == THEME_GRADIENT) return;
        Bitmap image = art.backgrounds[index];
        if (image == null || image.isRecycled()) return;
        float expand = 1f - wall;
        bitmap(image, -12, -14 - 4 * expand, 1304, 748, .35f + .65f * wall);
        color(fade(WHITE, 1));
        paint.setShader(skyTop);
        c.drawRect(0, 0, 1280, 208, paint);
        paint.setShader(skyBottom);
        c.drawRect(0, 208, 1280, 720, paint);
        paint.setShader(null);
    }

    void drawContent(long t, float load, float focus, float appear, float lift) {
        drawTopBar(appear);
        drawNow(t, appear, lift);
        drawWatch();
        drawDock(focus, load, lift);
    }

    /** Entrada exigida por ControlGlass: desenha só os cards (usado no vidro). */
    void drawCards(float focus, float load, float appear, float lift) {
        drawWatch();
        drawDock(focus, load, lift);
    }

    void focusRing(float x, float y, float w, float h, float r, float a) {
        outline(x - 1, y - 1, w + 2, h + 2, r + 1, 6f, fade(0x66102048, a));
        outline(x, y, w, h, r, 3f, fade(WHITE, a));
    }

    // ---- Topo ----------------------------------------------------------------

    void drawTopBar(float appear) {
        float rise = (1 - ease(appear)) * -10;
        for (int i = 0; i < 3; i++) {
            float x = PILL_X[i], w = PILL_W[i], y = PILL_Y + rise;
            boolean hot = mode == MAIN && zone == Z_PILLS && col == i;
            glass(x, y, w, PILL_H, PILL_H / 2, false, 1);
            if (hot) focusRing(x, y, w, PILL_H, PILL_H / 2, 1);
            int ink = fade(WHITE, 1);
            float iconX = x + 27, iconY = y + PILL_H / 2, icon = 20;
            if (i == 0) Icons.bag(c, paint, iconX, iconY, icon, ink);
            else if (i == 1) Icons.apps(c, paint, iconX, iconY, icon, ink);
            else Icons.gear(c, paint, iconX, iconY, icon, ink);
            label(PILL_NAMES[i], x + 46, iconY, 19, medium, ink, -1, w - 56);
        }
        // hora e data reais
        boolean clockHot = mode == MAIN && zone == Z_STATE && col == 0;
        if (clockHot) {
            round(CLOCK_RIGHT - 150, PILL_Y + rise - 2, 156, PILL_H + 4, 24, 0x38ffffff);
        }
        type.setShadowLayer(6f, 0f, 2f, 0x66001a52);
        label(time, CLOCK_RIGHT, DISK_Y - 6 + rise, 27, strong, WHITE, 1, 0);
        label(date, CLOCK_RIGHT, DISK_Y + 17 + rise, 13, normal, INK_SOFT, 1, 0);
        type.clearShadowLayer();
        for (int i = 0; i < 2; i++) {
            float cx = i == 0 ? DISK_WIFI : DISK_STORAGE, cy = DISK_Y + rise;
            boolean hot = mode == MAIN && zone == Z_STATE && col == i + 1;
            disc(cx, cy, DISK_R, hot ? 0x4dffffff : 0x2bffffff);
            outline(cx - DISK_R, cy - DISK_R, DISK_R * 2, DISK_R * 2, DISK_R, 1.3f, 0x5cffffff);
            if (hot) focusRing(cx - DISK_R, cy - DISK_R, DISK_R * 2, DISK_R * 2, DISK_R, 1);
            if (i == 0) Icons.wifi(c, paint, cx, cy, 20, WHITE, wifiStrength);
            else Icons.storage(c, paint, cx, cy, 20, storageUsed, WHITE);
        }
    }

    // ---- Tocando agora -------------------------------------------------------

    void drawNow(long t, float appear, float lift) {
        NowPlaying.Track track = media.now();
        float x = COVER_X, y = COVER_Y + (1 - ease(appear)) * 14;
        if (track == null) {
            label("TOCANDO AGORA", NOW_TEXT, EYEBROW_Y, 14, medium, INK_LABEL, -1, 0);
            label("Nada tocando agora", NOW_TEXT, TITLE_Y, 26, strong, WHITE, -1, NOW_RIGHT - NOW_TEXT);
            String hint =
                    media.granted()
                            ? "Abra um app de música ou de vídeo."
                            : "Toque para permitir o acesso a notificações.";
            label(hint, NOW_TEXT, SUB_Y, 18, normal, INK_SOFT, -1, NOW_RIGHT - NOW_TEXT);
            if (!media.granted()) {
                boolean hot = mode == MAIN && zone == Z_NOW;
                float px = NOW_TEXT, pw = 168, ph = 44, py = SUB_Y + 26;
                round(px, py, pw, ph, ph / 2, WHITE);
                if (hot) focusRing(px, py, pw, ph, ph / 2, 1);
                label("Permitir", px + pw / 2, py + ph / 2, 18, medium, INK_DARK, 0, 0);
            }
            return;
        }
        // capa
        dropShadow(x - 16, y + 6, COVER_S + 32, COVER_S + 40, .5f);
        c.save();
        mask(x, y, COVER_S, COVER_S, COVER_R);
        if (track.art != null && !track.art.isRecycled()) {
            float scale =
                    Math.max(
                            COVER_S / (float) track.art.getWidth(),
                            COVER_S / (float) track.art.getHeight());
            float w = track.art.getWidth() * scale, h = track.art.getHeight() * scale;
            bitmap(track.art, x + (COVER_S - w) / 2, y + (COVER_S - h) / 2, w, h, 1);
        } else {
            round(x, y, COVER_S, COVER_S, COVER_R, 0x662a63c9);
            bloom(x + COVER_S / 2, y + COVER_S / 2, 200, 200, 0xff9ed4ff, .3f);
            Icons.note(c, paint, x + COVER_S / 2, y + COVER_S / 2, 46, 0xccffffff);
        }
        c.restore();
        outline(x, y, COVER_S, COVER_S, COVER_R, 1.3f, 0x66ffffff);
        // selo do app de origem
        round(x + COVER_S - 44, y - 8, 40, 40, 13, 0xebffffff);
        Icons.note(c, paint, x + COVER_S - 24, y + 12, 20, 0xff1466e0);

        String eyebrow =
                (track.playing ? "TOCANDO AGORA" : "EM PAUSA")
                        + "  ·  "
                        + (track.app == null ? "" : track.app.toUpperCase(pt));
        label(eyebrow, NOW_TEXT, EYEBROW_Y, 14, medium, INK_LABEL, -1, NOW_RIGHT - NOW_TEXT);
        type.setShadowLayer(8f, 0f, 3f, 0x73001033);
        label(track.title, NOW_TEXT, TITLE_Y, 38, strong, WHITE, -1, NOW_RIGHT - NOW_TEXT);
        type.clearShadowLayer();
        label(
                track.subtitle == null ? "" : track.subtitle,
                NOW_TEXT,
                SUB_Y,
                19,
                normal,
                INK_SOFT,
                -1,
                NOW_RIGHT - NOW_TEXT);
        // transporte
        boolean activeNow = mode == MAIN && zone == Z_NOW;
        for (int i = 0; i < 3; i++) {
            float cx = NowControls.x(i), cy = NowControls.Y, r = NowControls.radius(i);
            boolean hot = activeNow && controls.option == i;
            if (i == NowControls.PLAY) {
                disc(cx, cy, r, WHITE);
            } else {
                glass(cx - r, cy - r, r * 2, r * 2, r, false, 1);
            }
            if (hot) focusRing(cx - r - 1, cy - r - 1, r * 2 + 2, r * 2 + 2, r + 1, 1);
            int ink = i == NowControls.PLAY ? 0xff0d2a63 : WHITE;
            if (i == NowControls.PLAY) {
                if (track.playing) {
                    // O círculo branco mostra as duas barras quando está tocando.
                    Icons.bar(c, paint, cx - 7.5f, cy - 9, 6, 18, 2, ink);
                    Icons.bar(c, paint, cx + 1.5f, cy - 9, 6, 18, 2, ink);
                } else {
                    Icons.triangle(c, paint, cx + 1.5f, cy, 8f, ink, false);
                }
            } else if (i == NowControls.PREV) {
                Icons.triangle(c, paint, cx + 2.5f, cy, 6.5f, ink, true);
                Icons.bar(c, paint, cx - 9, cy - 8, 3, 16, 1.5f, ink);
            } else {
                Icons.triangle(c, paint, cx - 2.5f, cy, 6.5f, ink, false);
                Icons.bar(c, paint, cx + 6, cy - 8, 3, 16, 1.5f, ink);
            }
        }
        // pílula Ouvir
        float px = NowControls.PILL_X, pw = NowControls.PILL_W, ph = NowControls.PILL_H;
        float py = NowControls.Y - ph / 2;
        boolean ouv = activeNow && controls.option == NowControls.OPEN;
        round(px, py, pw, ph, ph / 2, WHITE);
        if (ouv) focusRing(px, py, pw, ph, ph / 2, 1);
        Icons.speaker(c, paint, px + 30, py + ph / 2, 18, INK_DARK);
        label("Ouvir", px + 96, py + ph / 2, 18, medium, INK_DARK, 0, 0);
        // progresso
        drawProgress(track);
    }

    void drawProgress(NowPlaying.Track track) {
        long position = Math.max(0, track.position);
        float fraction = track.fraction();
        if (track.duration > 0) position = Math.min(position, track.duration);
        round(BAR_X, BAR_Y, BAR_W, 6, 3, 0x4dffffff);
        if (fraction > 0) {
            round(BAR_X, BAR_Y, BAR_W * fraction, 6, 3, WHITE);
            disc(BAR_X + BAR_W * fraction, BAR_Y + 3, 7, WHITE);
        }
        label(fmtTime((int) (position / 1000)), BAR_X, BAR_Y + 26, 14, normal, INK_LABEL, -1, 0);
        String right =
                track.duration > 0
                        ? "−" + fmtTime((int) ((track.duration - position) / 1000))
                        : "–:––";
        label(right, BAR_X + BAR_W, BAR_Y + 26, 14, normal, INK_LABEL, 1, 0);
    }

    // ---- Continuar assistindo ------------------------------------------------

    void drawWatch() {
        int total = watchCount();
        if (total == 0) return;
        label("CONTINUAR ASSISTINDO", WATCH_X, WATCH_LABEL_Y, 14, medium, INK_LABEL, -1, 0);
        List<NowPlaying.Track> list = media.watching();
        boolean activeWatch = mode == MAIN && zone == Z_WATCH;
        for (int i = 0; i < list.size(); i++) {
            float x = WATCH_X + (i - watchShift) * (WATCH_W + WATCH_GAP);
            if (x > 1290) break;
            if (x + WATCH_W < -20) continue;
            watchCard(list.get(i), x, WATCH_Y, activeWatch && col == i);
        }
    }

    void watchCard(NowPlaying.Track track, float x, float y, boolean hot) {
        float scale = 1f + (hot ? .035f : 0f);
        c.save();
        if (scale != 1f) c.scale(scale, scale, x + WATCH_W / 2, y + WATCH_H / 2);
        dropShadow(x - 10, y + 4, WATCH_W + 20, WATCH_H + 26, hot ? .45f : .28f);
        c.save();
        mask(x, y, WATCH_W, WATCH_H, 14);
        if (track.art != null && !track.art.isRecycled()) {
            float s =
                    Math.max(
                            WATCH_W / (float) track.art.getWidth(),
                            WATCH_H / (float) track.art.getHeight());
            float w = track.art.getWidth() * s, h = track.art.getHeight() * s;
            bitmap(track.art, x + (WATCH_W - w) / 2, y + (WATCH_H - h) / 2, w, h, 1);
            round(x, y + WATCH_H * .45f, WATCH_W, WATCH_H, 0, 0x66000c24);
        } else {
            round(x, y, WATCH_W, WATCH_H, 14, 0x59356fbd);
            label(
                    track.app.toUpperCase(pt),
                    x + 14,
                    y + 22,
                    13,
                    medium,
                    0xccffffff,
                    -1,
                    WATCH_W - 28);
        }
        c.restore();
        outline(x, y, WATCH_W, WATCH_H, 14, 1.2f, 0x4dffffff);
        if (hot) focusRing(x, y, WATCH_W, WATCH_H, 14, 1);
        // barra vermelha de progresso
        float fraction = track.fraction();
        float barX = x + 14, barW = WATCH_W - 28, barY = y + WATCH_H - 14;
        round(barX, barY, barW, 5, 2.5f, 0x66ffffff);
        if (fraction > 0) round(barX, barY, Math.max(2, barW * fraction), 5, 2.5f, RED);
        c.restore();
        // duas linhas de título, fora do card
        type.setShadowLayer(5f, 0f, 2f, 0x8c00102c);
        label(
                track.app,
                x,
                y + WATCH_H + 20,
                12,
                medium,
                hot ? WHITE : INK_LABEL,
                -1,
                WATCH_W);
        wrap(track.title, x, y + WATCH_H + 40, 15, medium, WHITE, WATCH_W, 19, 2);
        type.clearShadowLayer();
    }

    // ---- Favoritos -----------------------------------------------------------

    void drawDock(float focus, float load, float lift) {
        label("APLICATIVOS FAVORITOS", DOCK_X, DOCK_LABEL_Y, 14, medium, INK_LABEL, -1, 0);
        panel(DOCK_X, DOCK_Y, DOCK_W, DOCK_H, DOCK_R, 1);
        if (!lite) {
            bloom(DOCK_X + 40, DOCK_Y + 20, 420, 90, 0xff9ed4ff, .16f);
            bloom(DOCK_X + DOCK_W - 40, DOCK_Y + DOCK_H - 20, 420, 90, 0xff9ed4ff, .12f);
        }
        boolean dockActive = mode == MAIN && zone == Z_DOCK;
        float mix = ease(clip(focus * 1.26f));
        for (int i = 0; i < 6; i++) {
            float weight =
                    dockActive && col == i
                            ? pop(focus)
                            : dockActive && prevCol == i ? 1 - mix : 0f;
            favorite(i, CARD_X0 + i * CARD_STEP, CARD_Y, CARD_W, CARD_H, weight, lift);
        }
        if (editing) {
            round(DOCK_X, DOCK_Y - 62, 560, 46, 23, 0xe60b2d6b);
            label(
                    "Editando o Dock  ·  escolha um app e pressione OK",
                    DOCK_X + 24,
                    DOCK_Y - 39,
                    17,
                    medium,
                    WHITE,
                    -1,
                    520);
        }
    }

    void favorite(int index, float x, float y, float w, float h, float weight, float lift) {
        Catalog.Item item = data.dock[index];
        if (item == null) item = data.builtins[0];
        float scale = .965f + .055f * weight;
        if (weight > .01f && held) scale -= .03f * ease(lift);
        c.save();
        c.translate(x + w / 2, y + h / 2);
        c.scale(scale, scale);
        c.translate(-(x + w / 2), -(y + h / 2));
        Artwork.Card card = art.get(item);
        int tint = card != null ? card.tint : 0xff3c6bbd;
        if (weight > .01f) dropShadow(x - 12, y - 4, w + 24, h + 32, .28f + .42f * weight);
        shader(tileShade(item, tint), x, y, w, h, 18, false, 1);
        if (card != null && card.icon != null && !card.icon.isRecycled()) {
            float size = Math.min(w, h) * .54f;
            float ratio = card.icon.getWidth() / (float) card.icon.getHeight();
            float iw = size * ratio, ih = size;
            if (iw > size) {
                iw = size;
                ih = size / ratio;
            }
            bitmap(card.icon, x + (w - iw) / 2, y + (h - ih) / 2, iw, ih, 1);
        } else {
            label(
                    item.name.length() > 0 ? item.name.substring(0, 1) : "?",
                    x + w / 2,
                    y + h / 2,
                    34,
                    strong,
                    WHITE,
                    0,
                    0);
        }
        // brilho de vidro por cima
        if (!lite) bloom(x + w / 2, y + 2, w * .8f, 26, 0xffffffff, .34f);
        outline(x + .8f, y + .8f, w - 1.6f, h - 1.6f, 18, 1.3f, 0x59ffffff);
        c.restore();
        if (weight > .01f) focusRing(x, y, w, h, 18, weight);
    }

    /** Shader por app, criado uma vez. Evita alocar gradiente a cada quadro. */
    Shader tileShade(Catalog.Item item, int tint) {
        String key = item.id + "|" + tint;
        Shader shade = cardShades.get(key);
        if (shade != null) return shade;
        int top = lighten(tint, .22f), bottom = darken(tint, .46f);
        shade =
                vertical(
                        new int[] {top, tint, bottom},
                        new float[] {0, .55f, 1});
        if (cardShades.size() > 24) cardShades.clear();
        cardShades.put(key, shade);
        return shade;
    }

    static int lighten(int color, float amount) {
        int r = Color.red(color), g = Color.green(color), b = Color.blue(color);
        r += Math.round((255 - r) * amount);
        g += Math.round((255 - g) * amount);
        b += Math.round((255 - b) * amount);
        return Color.rgb(r, g, b);
    }

    static int darken(int color, float amount) {
        return Color.rgb(
                Math.round(Color.red(color) * (1 - amount)),
                Math.round(Color.green(color) * (1 - amount)),
                Math.round(Color.blue(color) * (1 - amount)));
    }

    // ---- Grade de aplicativos ------------------------------------------------

    void grid(float amount) {
        c.save();
        c.translate(0, 46 * (1 - amount));
        c.save();
        mask(48, 92, 1184, 616, 40);
        color(0x8c04163a);
        c.drawRect(48, 92, 1232, 708, paint);
        c.restore();
        glass(48, 92, 1184, 616, 40, true, 1);
        label("Aplicativos", 88, 142, 30, strong, WHITE, -1, 600);
        int total = data.grid.size();
        label(
                total == 1 ? "1 app instalado" : total + " apps instalados",
                1192,
                142,
                16,
                normal,
                INK_SOFT,
                1,
                0);
        if (editing) {
            round(748, 118, 444, 48, 24, 0xfff3f8ff);
            label(
                    "Escolha o app e pressione OK",
                    970,
                    142,
                    17,
                    medium,
                    INK_DARK,
                    0,
                    404);
        }
        line(88, 176, 1192, 176, 1, 0x2effffff);
        if (total == 0) {
            label(
                    "Nenhum aplicativo instalado.",
                    640,
                    380,
                    22,
                    normal,
                    INK_SOFT,
                    0,
                    0);
            c.restore();
            return;
        }
        c.save();
        mask(48, 190, 1184, 508, 34);
        int first = Math.max(0, (int) (scroll / GRID_DY) - 1);
        int last = Math.min((total + 5) / 6 - 1, first + 6);
        for (int r = first; r <= last; r++) {
            for (int k = 0; k < 6; k++) {
                int index = r * 6 + k;
                if (index >= total) break;
                float x = GRID_X + k * GRID_DX, y = GRID_Y + r * GRID_DY - scroll;
                if (y < 96 || y + GRID_H > 706) continue;
                gridCard(data.grid.get(index), x, y, mode == APPS && row == r && col == k, amount);
            }
        }
        c.restore();
        label(
                "OK abre  ·  Segure OK para editar o Dock  ·  Voltar fecha",
                640,
                690,
                15,
                normal,
                0xccdcecff,
                0,
                0);
        c.restore();
    }

    void gridCard(Catalog.Item item, float x, float y, boolean hot, float amount) {
        float scale = hot ? 1.045f : 1f;
        c.save();
        if (hot) c.scale(scale, scale, x + GRID_W / 2, y + GRID_H / 2);
        if (hot) dropShadow(x - 8, y - 2, GRID_W + 16, GRID_H + 26, .5f);
        Artwork.Card card = art.get(item);
        if (card != null && card.art != null && !card.art.isRecycled()) {
            c.save();
            mask(x, y, GRID_W, GRID_H, 14);
            bitmap(card.art, x, y, GRID_W, GRID_H, 1);
            c.restore();
        } else {
            shader(tileShade(item, card != null ? card.tint : 0xff3c6bbd), x, y, GRID_W, GRID_H, 14,
                    false, 1);
            label(item.name, x + GRID_W / 2, y + GRID_H / 2, 16, medium, WHITE, 0, GRID_W - 20);
        }
        outline(x, y, GRID_W, GRID_H, 14, 1.2f, hot ? 0xffffffff : 0x40ffffff);
        if (hot) focusRing(x, y, GRID_W, GRID_H, 14, 1);
        c.restore();
    }

    // ---- Menus (papéis de parede e edição do Dock) ---------------------------

    float menuTop() {
        return displayed == PIN ? 187 : 169;
    }

    float menuStep() {
        return displayed == PIN ? 82 : 104;
    }

    void menu(float amount, float choice) {
        c.save();
        c.translate(520 * (1 - amount), 0);
        glass(798, 44, 438, 632, 39, true, 1);
        bloom(952, 150, 400, 224, 0xff69baff, .12f);
        float x = 831;
        String title = displayed == THEMES ? "Papéis de parede" : "Editar Dock";
        label(title, x, 100, 30, strong, WHITE, -1, 368);
        if (displayed == PIN && pinned != null)
            label("Posição de " + pinned.name, x, 145, 19, normal, INK_SOFT, -1, 366);
        int n = displayed == THEMES ? THEME_GRADIENT + 1 : 5;
        float top = menuTop(), step = menuStep(), h = step - 10;
        for (int j = 0; j < n; j++) round(821, top + j * step, 392, h, 18, 0x1affffff);
        float pos = previousOption + (option - previousOption) * ease(choice);
        round(821, top + pos * step, 392, h, 18, 0xfff3f8ff);
        for (int j = 0; j < n; j++) {
            float y = top + j * step + h / 2;
            boolean hot = option == j;
            int ink = hot ? 0xff142042 : WHITE, secondary = hot ? 0xff536682 : 0xc5eeffff;
            if (displayed == THEMES) {
                c.save();
                mask(837, y - 32, 114, 64, 11);
                if (j == THEME_GRADIENT) {
                    paint.setShader(
                            new LinearGradient(
                                    837,
                                    y - 32,
                                    951,
                                    y + 32,
                                    new int[] {SKY_TOP, 0xff1557e6, SKY_BOTTOM},
                                    null,
                                    Shader.TileMode.CLAMP));
                    color(WHITE);
                    c.drawRect(837, y - 32, 951, y + 32, paint);
                    paint.setShader(null);
                } else {
                    bitmap(
                            art.preview[j] != null ? art.preview[j] : art.backgrounds[j],
                            837,
                            y - 32,
                            114,
                            64,
                            1);
                }
                c.restore();
                outline(837, y - 32, 114, 64, 11, 1.1f, 0x40ffffff);
                label(themeName(j), 970, y, 21, medium, ink, -1, 182);
                if (theme == j) {
                    disc(1181, y, 13, 0xff2089fc);
                    Icons.check(c, paint, 1181, y, 9, WHITE);
                }
            } else {
                Catalog.Item it = data.dock[j + 1];
                Artwork.Card card = art.get(it);
                if (card != null && card.icon != null)
                    bitmap(card.icon, 843, y - 22, 44, 44, 1);
                label(
                        it == null ? "" : it.name,
                        900,
                        y,
                        20,
                        medium,
                        ink,
                        -1,
                        240);
                label(String.valueOf(j + 2), 1182, y, 18, secondary, 1, 0);
            }
        }
        String hint =
                displayed == PIN
                        ? "OK para substituir ou trocar de lugar"
                        : "OK para aplicar o fundo";
        label(hint, 1017, 631, 17, normal, 0xdff1f6ff, 0, 391);
        c.restore();
    }

    // ---- Recentes ------------------------------------------------------------

    void recent(float p) {
        c.save();
        c.translate(0, -390 * (1 - p));
        int n = data.recent.size();
        float w = Math.max(540, n * 194 + 50);
        glass(640 - w / 2, 100, w, 317, 36, true, 1);
        label("Recentes", 640, 151, 30, strong, WHITE, 0, 0);
        if (n == 0) {
            center("Seus apps recentes aparecerão aqui.", 640, 235, 21, INK_SOFT);
            round(505, 303, 270, 60, 30, WHITE);
            center("Ver todos os apps", 640, 333, 21, INK_DARK);
        }
        for (int i = 0; i < n; i++) {
            Catalog.Item item = data.recent.get(i);
            Artwork.Card card = art.get(item);
            float x = 640 + (i - (n - 1) * .5f) * 194;
            c.save();
            c.translate(x, 264);
            float mix = ease(progress(now(), optionStart, 190));
            float hi = i == option ? mix : i == previousOption ? 1 - mix : 0;
            if (hi > 0) {
                c.scale(1 + .125f * hi, 1 + .125f * hi);
                outline(-85, -52, 170, 104, 15, 4, fade(WHITE, hi));
            }
            if (card != null && card.art != null) bitmap(card.art, -85, -51.67f, 170, 103.34f, 1);
            c.restore();
            label(item.name, x, 355, 18, medium, i == option ? WHITE : INK_SOFT, 0, 181);
        }
        c.restore();
    }

    // ---- Busca ---------------------------------------------------------------

    int resultTop() {
        return Math.max(0, Math.min(matches.size() - 6, resultIndex - 4));
    }

    void search(float amount) {
        c.save();
        c.translate(0, 710 * (1 - amount));
        glass(162, 58, 956, 604, 38, true, 1);
        label("Buscar", 211, 119, 30, strong, WHITE, -1, 0);
        round(341, 90, 339, 58, 21, 0x68041033);
        label(
                query.isEmpty() ? "Nome do aplicativo" : query,
                361,
                119,
                21,
                normal,
                query.isEmpty() ? 0xb3dce8ff : WHITE,
                -1,
                300);
        label("Aplicativos", 742, 119, 25, medium, WHITE, -1, 0);
        line(708, 106, 708, 608, 1, 0x39ffffff);
        float keyFade = ease(progress(now(), keyTime, 160));
        for (int i = 0; i < 39; i++) {
            boolean on = !resultFocus && keyIndex == i;
            float w = i < 36 ? 80 : 160, x = 207 + (i % 6) * w, y = 180 + (i / 6) * 61;
            float amountOn =
                    on
                            ? (oldKey == i && !oldResultFocus ? 1 : keyFade)
                            : !oldResultFocus && oldKey == i ? 1 - keyFade : 0;
            round(x, y, w - 9, 53, 15, 0x25ffffff);
            if (amountOn > 0)
                round(
                        x - 1.5f * amountOn,
                        y - 1.5f * amountOn,
                        w - 9 + 3 * amountOn,
                        53 + 3 * amountOn,
                        16,
                        fade(WHITE, amountOn));
            center(
                    i < 36 ? KEYLABELS[i] : EDITKEYS[i - 36],
                    x + (w - 9) / 2,
                    y + 26,
                    i < 36 ? 22 : 19,
                    on ? 0xff19274a : WHITE);
        }
        if (matches.isEmpty()) label("Nenhum app encontrado", 906, 354, 21, normal, INK_SOFT, 0, 330);
        int first = resultTop();
        for (int i = first; i < Math.min(first + 6, matches.size()); i++) {
            float y = 172 + (i - first) * 72;
            boolean on = resultIndex == i && resultFocus;
            Catalog.Item item = matches.get(i);
            Artwork.Card card = art.get(item);
            round(726, y, 356, 65, 17, 0x15ffffff);
            float amountOn =
                    on
                            ? (oldResult == i && oldResultFocus ? 1 : keyFade)
                            : oldResultFocus && oldResult == i ? 1 - keyFade : 0;
            if (amountOn > 0) round(726, y, 356, 65, 17, fade(WHITE, amountOn));
            if (card != null && card.art != null) bitmap(card.art, 738, y + 10, 74, 45, 1);
            label(item.name, 828, y + 32, 19, medium, on ? 0xff19274a : WHITE, -1, 239);
        }
        if (matches.size() > 6)
            label(
                    (first + 1)
                            + " – "
                            + Math.min(first + 6, matches.size())
                            + " de "
                            + matches.size(),
                    907,
                    626,
                    16,
                    normal,
                    INK_SOFT,
                    0,
                    0);
        c.restore();
    }
}
