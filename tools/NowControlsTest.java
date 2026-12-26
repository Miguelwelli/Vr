package br.lume.tv;

public final class NowControlsTest {
    static void check(boolean condition) {
        if (!condition) throw new AssertionError();
    }

    public static void main(String[] args) {
        NowControls controls = new NowControls();
        check(!controls.focused);
        controls.enter();
        check(controls.focused && controls.option == NowControls.PLAY);
        controls.move(-1);
        controls.move(-1);
        check(controls.option == NowControls.PREV);
        for (int i = 0; i < 3; i++) {
            int x = NowControls.x(i);
            check(NowControls.at(x, NowControls.Y) == i && controls.option == i);
            check(NowControls.at(x + NowControls.radius(i), NowControls.Y) == i);
            check(NowControls.at(x, NowControls.Y + 44) == -1);
            controls.move(1);
        }
        controls.move(1);
        check(controls.option == NowControls.OPEN);
        check(NowControls.at(NowControls.PILL_X + 40, NowControls.Y) == NowControls.OPEN);
        check(NowControls.at(NowControls.PILL_X + NowControls.PILL_W + 12, NowControls.Y) == -1);
        controls.leave();
        check(!controls.focused);
        controls.enter();
        check(controls.option == NowControls.PLAY);
        System.out.println("OK • foco, limites e toque dos quatro controles.");
    }
}
