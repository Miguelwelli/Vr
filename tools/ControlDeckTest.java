package br.lume.tv;

import java.util.ArrayDeque;
import java.util.HashSet;

// Plain Java tests. No Android SDK or APK is needed.
class ControlDeckTest {
    static void check(boolean ok) {
        if (!ok) throw new AssertionError();
    }

    public static void main(String[] args) {
        ControlDeck deck = new ControlDeck();
        ArrayDeque<Integer> pending = new ArrayDeque<>();
        HashSet<Integer> seen = new HashSet<>();
        int[][] directions = {{1, 0}, {0, 1}, {-1, 0}, {0, -1}};
        pending.add(0);
        while (!pending.isEmpty()) {
            int pos = pending.removeFirst();
            if (!seen.add(pos)) continue;
            for (int[] dir : directions) {
                deck.show(ControlDeck.GENERAL, pos);
                deck.move(dir[0], dir[1]);
                check(deck.focus >= -1 && deck.focus < deck.length());
                if (deck.focus >= 0) pending.add(deck.focus);
            }
            int[] b = ControlDeck.BOXES[pos];
            check(deck.hit(ControlDeck.X + b[0] + b[2] / 2,
                    ControlDeck.Y + b[1] + b[3] / 2) == pos);
        }
        check(seen.size() == 9);
        deck.show(ControlDeck.GENERAL, ControlDeck.TAB);
        deck.move(-1, 0);
        check(deck.page == ControlDeck.HOME);
        deck.move(1, 0);
        deck.move(1, 0);
        check(deck.page == ControlDeck.PROFILES);
        deck.profile = 1;
        deck.move(0, 1);
        check(deck.focus == 1);
        deck.move(0, -1);
        deck.move(0, -1);
        check(deck.focus == ControlDeck.TAB);
        for (int p = 0; p < ControlDeck.NAMES.length; p++) {
            if (p == ControlDeck.GENERAL) continue;
            deck.show(p, 0);
            for (int j = 0; j < deck.length(); j++) {
                check(deck.hit(ControlDeck.X + 60, ControlDeck.FIRST + j * ControlDeck.STEP + 25) == j);
                check(deck.focus == j);
                check(!deck.description().isEmpty());
                deck.move(0, 1);
            }
            check(deck.focus == deck.length() - 1);
            check(deck.upLevel() == (p > ControlDeck.PROFILES));
            if (p > ControlDeck.PROFILES) check(deck.page == ControlDeck.GENERAL);
        }
        deck.show(ControlDeck.TIMER, 0);
        check(deck.length() == 4);
        deck.remaining = "15 min";
        check(deck.length() == 5 && deck.hit(960, 416) == 4);
        check(deck.hit(75, 220) == ControlDeck.BACK);
        for (int i = 0; i < 3; i++)
            check(deck.hit(1100 + i * 54, 54) == ControlDeck.FIRST_TAB + i);
        System.out.println("OK: 9 controls, tabs, focus, touch, submenus and timer.");
    }
}
