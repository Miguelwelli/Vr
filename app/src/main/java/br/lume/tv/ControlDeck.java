package br.lume.tv;

// Geometry, focus graph and drawing commands are independent of the device and its services.
final class ControlDeck {
    static final int HOME = 0, GENERAL = 1, PROFILES = 2, POWER = 3, AUDIO = 4,
            TIMER = 5, FAMILY = 6;
    static final int TAB = -1;
    static final int SLEEP = 0, NETWORK = 1, QUIET = 2, SOUND = 3, ALARM = 4,
            PAD = 5, ACCESS = 6, PARENT = 7, SEARCH = 8;
    static final int X = 872, Y = 96, W = 354, STEP = 58, FIRST = 159;
    static final int[] MINUTES = {15, 30, 60, 120};
    static final String[] TITLES = {"Tela de Início", "Central de Controle", "Perfis do Lume",
            "Repouso", "Áudio", "Timer de repouso", "Família"};
    static final String[][] NAMES = {
        {"Papéis de parede", "Editar Dock", "Modo leve", "Tela inicial padrão", "Ajustes do Android", "Lume Store"},
        {"Repouso", "Rede", "Não Perturbe", "Áudio", "Timer de repouso",
                "Controles Bluetooth", "Acessibilidade", "Família", "Buscar"},
        {"Principal", "Visitas"},
        {"Descanso agora", "Descanso automático", "Ajustes de tela"},
        {"Volume", "Dispositivos Bluetooth", "Ajustes de som"},
        {"15 minutos", "30 minutos", "1 hora", "2 horas", "Cancelar timer"},
        {"Ajustes do Android"}
    };
    static final String[][] NOTES = {
        {}, {}, {"Cada perfil tem seu próprio Dock,", "histórico e papel de parede."},
        {"Paisagens e relógio do Lume.", "Qualquer tecla volta. Não é", "bloqueio do sistema."},
        {"Use as setas para ajustar o volume."},
        {"Mostra o descanso do Lume."},
        {"Procure os controles parentais", "nos ajustes da TV Box, se disponíveis."}
    };
    // Left, top, width, height in local coordinates, in the same order as the action constants.
    static final int[][] BOXES = {
        {0, 0, 170, 170}, {184, 0, 170, 78}, {184, 92, 170, 78},
        {0, 184, 170, 78}, {184, 184, 170, 78},
        {0, 276, 78, 78}, {92, 276, 78, 78}, {184, 276, 78, 78}, {276, 276, 78, 78}
    };
    // Left, right, up, down. The large power control spans two rows.
    static final int[][] ROUTES = {
        {0, 1, TAB, 3}, {0, 1, TAB, 2}, {0, 2, 1, 4}, {3, 4, 0, 5}, {3, 4, 2, 7},
        {5, 6, 3, 5}, {5, 7, 3, 6}, {6, 8, 4, 7}, {7, 8, 4, 8}
    };
    static final int[] GLYPHS = {3, 4, 6, 7, 8, 9, 10, 11, 12};
    static final int WHITE = 0xffffffff, SOFT = 0xd9eff6ff, INK = 0xff101828;
    static final int NONE = -100, BACK = -10, FIRST_TAB = -4;
    int page = GENERAL, focus = TAB, previous = TAB, profile;
    int gain, maximum = 1;
    boolean fixed, quiet, light, wired;
    String time = "", connection = "Rede", status = "Ajustes", remaining = "", percent = "", saver = "5 min";

    interface Surface {
        void plate(float x, float y, float w, float h, float r, float highlight);
        void fill(float x, float y, float w, float h, float r, int color);
        void glyph(int id, float x, float y, float size, int color);
        void text(String name, float x, float y, float size, int color, int align, float max);
        void begin(float x, float y, float scale);
        void end();
    }

    void show(int p, int f) {
        page = p;
        focus = previous = f;
    }

    int length() {
        if (page == TIMER && remaining.isEmpty()) return 4;
        return NAMES[page].length;
    }

    void select(int next) {
        if (focus == next) return;
        previous = focus;
        focus = next;
    }

    void move(int dx, int dy) {
        if (focus == TAB) {
            if (dx != 0) show(Math.max(0, Math.min(2, page + dx)), TAB);
            else if (dy > 0) select(page == PROFILES ? profile : 0);
        } else if (page == GENERAL) {
            select(ROUTES[focus][dx < 0 ? 0 : dx > 0 ? 1 : dy < 0 ? 2 : 3]);
        } else if (dy != 0) {
            select(Math.max(page <= PROFILES ? TAB : 0, Math.min(length() - 1, focus + dy)));
        }
    }

    boolean upLevel() {
        if (page <= PROFILES) return false;
        int item = page == AUDIO ? SOUND : page == TIMER ? ALARM : page == FAMILY ? PARENT : SLEEP;
        show(GENERAL, item);
        return true;
    }

    int tab() { return page <= PROFILES ? page : GENERAL; }

    int height() {
        if (page == GENERAL) return W;
        return 77 + STEP * length() + (NOTES[page].length == 0 ? 0 : 12 + 21 * NOTES[page].length);
    }

    String description() {
        if (focus == TAB) return TITLES[page];
        if (page == GENERAL && focus == NETWORK) return connection + ", " + status;
        if (page == GENERAL && focus == ALARM && !remaining.isEmpty()) return "Timer, " + remaining;
        if (page == HOME && focus == 2) return light ? "Modo leve ativado" : "Modo leve desativado";
        if (page == AUDIO && focus == 0) return fixed ? "Volume fixo" : "Volume " + percent;
        if (page == POWER && focus == 1) return "Descanso automático, " + saver;
        return NAMES[page][focus];
    }

    int hit(float x, float y) {
        if (y >= 24 && y < 83 && x >= 1074 && x < 1235)
            return FIRST_TAB + Math.min(2, (int) ((x - 1074) / 54));
        if (x < X - 10 || x > X + W + 10 || y < Y - 9 || y > Y + height() + 9) return BACK;
        if (page == GENERAL) {
            for (int i = 0; i < BOXES.length; i++) {
                int[] b = BOXES[i];
                float u = x - X - b[0], v = y - Y - b[1];
                if (u >= -5 && u <= b[2] + 5 && v >= -5 && v <= b[3] + 5) return i;
            }
        } else {
            if (y < FIRST && x < X + 57) return BACK;
            if (y >= FIRST && y < FIRST + length() * STEP) return (int) ((y - FIRST) / STEP);
        }
        return NONE;
    }

    static int blend(int a, int b, float f) {
        int v = 0;
        for (int s = 0; s <= 24; s += 8) {
            int start = (a >>> s) & 255;
            v |= Math.round(start + (((b >>> s) & 255) - start) * f) << s;
        }
        return v;
    }

    float amount(int i, float progress) {
        if (focus == previous) return focus == i ? 1 : 0;
        return i == focus ? progress : i == previous ? 1 - progress : 0;
    }

    void draw(Surface s, float progress, float press, float toggle) {
        s.text(time, X + 3, 54, 21.5f, WHITE, -1, 142);
        for (int i = 0; i < 3; i++) {
            float x = 1100 + i * 54;
            boolean current = tab() == i;
            float t = current ? amount(TAB, progress) : 0;
            float r = 18 + 6 * t;
            if (current || i == PROFILES)
                s.fill(x - r, 54 - r, 2 * r, 2 * r, r,
                        current ? blend(0x44ecf4ff, WHITE, t)
                            : profile == 0 ? 0xff99afe1 : 0xff9583db);
            s.glyph(i, x, 54, i == PROFILES ? 33 : 28, current ? blend(WHITE, INK, t) : SOFT);
        }
        if (page == GENERAL) {
            for (int i = 0; i < BOXES.length; i++) {
                int[] b = BOXES[i];
                float x = X + b[0], y = Y + b[1], w = b[2], h = b[3];
                float t = amount(i, progress);
                float k = 1 + t * ((i >= PAD ? .095f : .048f) - press * .08f);
                s.begin(x + w / 2, y + h / 2, k);
                s.plate(x, y, w, h, i == SLEEP ? 42 : 39, t);
                tile(s, i, x, y, t);
                s.end();
            }
        } else {
            list(s, progress, press, toggle);
        }
    }

    void tile(Surface s, int i, float x, float y, float t) {
        int fg = blend(WHITE, INK, t);
        if (i == SLEEP) {
            s.glyph(3, x + 85, y + 72, 83, fg);
            s.text("Repouso", x + 85, y + 140, 19, fg, 0, 152);
        } else if (i >= PAD) {
            s.glyph(GLYPHS[i], x + 39, y + 39, i == PAD ? 50 : 41, fg);
        } else {
            int glyph = GLYPHS[i], tint = fg;
            String first, second = null;
            if (i == NETWORK) {
                if (wired) glyph = 5;
                tint = blend(0xff52bcff, 0xff087cf2, t);
                first = connection;
                second = status;
            } else if (i == QUIET) {
                first = "Não";
                second = "Perturbe";
                s.fill(x + 20, y + 21, 36, 36, 18, quiet ? 0xff896bfa : blend(0x40ffffff, 0x1e193869, t));
                if (quiet) tint = WHITE;
            } else if (i == SOUND) first = "Áudio";
            else {
                first = remaining.isEmpty() ? "Timer de" : "Timer";
                second = remaining.isEmpty() ? "Repouso" : remaining;
                if (!remaining.isEmpty()) tint = blend(0xffffcb71, 0xffd66700, t);
            }
            s.glyph(glyph, x + 38, y + 39, i == QUIET ? 26 : i == NETWORK ? 41 : 37, tint);
            s.text(first, x + 68, y + (second == null ? 39 : 28), 18.5f, fg, -1, 94);
            if (second != null)
                s.text(second, x + 68, y + 50, i == NETWORK ? 16.5f : 18.5f,
                        i == NETWORK ? blend(0xc8dbeaff, 0xff525f77, t) : fg, -1, 94);
        }
    }

    void list(Surface s, float progress, float press, float toggle) {
        s.plate(X, Y, W, height(), 38, 0);
        s.glyph(14, X + 33, 130, 23, WHITE);
        s.text(TITLES[page], X + W / 2, 130, 21, WHITE, 0, W - 88);
        for (int i = 0; i < length(); i++) {
            float y = FIRST + i * STEP + 26, t = amount(i, progress);
            s.begin(X + W / 2, y, 1 + (.018f - .043f * press) * t);
            int color = blend(WHITE, INK, t);
            s.fill(X + 14, y - 25.5f, W - 28, 51, 26, blend(0x20ffffff, 0xfffcfcff, t));
            if (page == AUDIO && i == 0) {
                s.glyph(15, X + 41, y, 29, color);
                if (fixed) s.text("Volume fixo", X + 74, y, 18, color, -1, 234);
                else {
                    s.fill(X + 68, y - 4, 189, 8, 4, blend(0x54ffffff, 0x2510233c, t));
                    float w = 189f * gain / Math.max(1, maximum);
                    if (w > 0) s.fill(X + 68, y - 4, w, 8, 4, blend(WHITE, 0xff187aff, t));
                    s.fill(X + 60 + w, y - 8, 16, 16, 8, blend(WHITE, 0xff187aff, t));
                    s.text(percent, X + W - 29, y, 16, color, 1, 57);
                }
            } else {
                s.text(page == POWER && i == 1 ? "Descanso automático: " + saver : NAMES[page][i],
                        X + 34, y, 18.5f, color, -1, 242);
                if (page == PROFILES && i == profile) s.glyph(13, X + W - 43, y, 23, color);
                else if (page == HOME && i == 2) {
                    float f = light ? toggle : 1 - toggle;
                    s.fill(X + W - 80, y - 13, 48, 26, 13, blend(0x70536385, 0xff21c76f, f));
                    s.fill(X + W - 77 + 22 * f, y - 10, 20, 20, 10, WHITE);
                }
            }
            s.end();
        }
        int pos = FIRST + length() * STEP + 13;
        for (String line : NOTES[page]) {
            String text = page == AUDIO && fixed ? "Volume controlado pelo dispositivo." : line;
            s.text(text, X + W / 2, pos, 15.5f, SOFT, 0, W - 30);
            pos += 21;
        }
    }
}
