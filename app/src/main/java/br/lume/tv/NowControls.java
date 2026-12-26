package br.lume.tv;

// Desenho, toque e controle remoto compartilham o mesmo índice e a mesma posição.
// Coordenadas da linha de transporte do painel "Tocando agora" (base 1280 x 720).
final class NowControls {
    static final int PREV = 0, PLAY = 1, NEXT = 2, OPEN = 3;
    static final int Y = 372, PILL_X = 406, PILL_W = 132, PILL_H = 44;
    /** Raio de toque: maior que o círculo desenhado, para o mouse não errar o alvo. */
    static final int TOUCH = 32;

    static int x(int i) {
        return 262 + 54 * i;
    }

    static int radius(int i) {
        return i == PLAY ? 26 : 21;
    }

    boolean focused;
    int option = PLAY;

    void enter() {
        focused = true;
        option = PLAY;
    }

    void leave() {
        focused = false;
    }

    void move(int dx) {
        option = Math.max(PREV, Math.min(OPEN, option + dx));
    }

    /** Índice sob o ponteiro, ou -1. Mesma geometria usada pelo desenho. */
    static int at(float x, float y) {
        float dy = y - Y;
        if (Math.abs(dy) > TOUCH) return -1;
        for (int i = PREV; i <= NEXT; i++) {
            float dx = x - x(i);
            if (dx * dx + dy * dy <= TOUCH * TOUCH) return i;
        }
        return x >= PILL_X - 6 && x <= PILL_X + PILL_W + 6 ? OPEN : -1;
    }
}
