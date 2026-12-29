"""Valida o caminho de desenho do HUD sem precisar de Tk/X11.

Injeta um ``tkinter`` falso em ``sys.modules`` e confere que o HUD realmente
manda os comandos de desenho (itemconfigure/coords) para o canvas.
"""

from __future__ import annotations

import sys
import types

import pytest

from safuel.hud import ConsoleHud, NullHud, make_hud
from safuel.mod import HudView
from safuel.stations import Station


class FakeWidget:
    def __init__(self, *args, **kwargs):
        self.calls = []

    def pack(self, *a, **k):
        self.calls.append(("pack", a, k))

    def bind(self, *a, **k):
        self.calls.append(("bind", a, k))

    def create_rectangle(self, *a, **k):
        self.calls.append(("create_rectangle", a, k))
        return 1

    def create_text(self, *a, **k):
        self.calls.append(("create_text", a, k))
        return 2

    def itemconfigure(self, *a, **k):
        self.calls.append(("itemconfigure", a, k))

    def coords(self, *a, **k):
        self.calls.append(("coords", a, k))


class FakeRoot(FakeWidget):
    def __init__(self, *args, **kwargs):
        super().__init__(*args, **kwargs)
        self.geometry_calls = []
        self.attributes_calls = []
        self.after_calls = []
        self.destroyed = False

    def title(self, *a):
        self.calls.append(("title", a, {}))

    def overrideredirect(self, flag):
        self.calls.append(("overrideredirect", (flag,), {}))

    def attributes(self, *a):
        self.attributes_calls.append(a)

    def geometry(self, value):
        self.geometry_calls.append(value)

    def configure(self, **k):
        self.calls.append(("configure", (), k))

    def after(self, ms, fn=None):
        self.after_calls.append(ms)

    def mainloop(self):  # não roda de verdade
        pass

    def destroy(self):
        self.destroyed = True

    def winfo_x(self):
        return 10

    def winfo_y(self):
        return 20


@pytest.fixture()
def fake_tk(monkeypatch):
    module = types.ModuleType("tkinter")
    holder = {}

    def make_root():
        root = FakeRoot()
        holder["root"] = root
        return root

    module.Tk = make_root
    module.Canvas = lambda *a, **k: FakeWidget(*a, **k)
    monkeypatch.setitem(sys.modules, "tkinter", module)
    return holder


def sample_view(**overrides) -> HudView:
    data = dict(
        in_vehicle=True,
        fraction=0.42,
        liters=25.2,
        capacity=60.0,
        speed_kmh=57.0,
        health=880.0,
        max_health=1000.0,
        money=1234.0,
        km_since_service=120.0,
        stalled=False,
        station=None,
        message="",
    )
    data.update(overrides)
    return HudView(**data)


def test_tkhud_draws_fuel_bar(fake_tk):
    from safuel.hud import TkHud

    hud = TkHud(scale=1.0)
    hud.render(sample_view())
    calls = hud.canvas.calls
    kinds = [c[0] for c in calls]
    assert "coords" in kinds  # posiciona a barra
    assert "itemconfigure" in kinds  # atualiza cor/texto
    # a barra precisa encolher junto com o tanque
    coords = [c for c in calls if c[0] == "coords"]
    assert coords[-1][1][2] < hud.width  # x2 da barra


def test_tkhud_handles_on_foot(fake_tk):
    from safuel.hud import TkHud

    hud = TkHud()
    hud.render(sample_view(in_vehicle=False, fraction=0.0))
    texts = [c[2].get("text") for c in hud.canvas.calls if c[0] == "itemconfigure"]
    assert any("a pé" in (t or "") for t in texts)


def test_tkhud_shows_station_and_stall(fake_tk):
    from safuel.hud import TkHud

    hud = TkHud()
    station = Station("Posto X", 1.0, 2.0, radius=15.0)
    hud.render(sample_view(station=station, stalled=True, message="ACABOU A GASOLINA"))
    texts = [c[2].get("text") or "" for c in hud.canvas.calls if c[0] == "itemconfigure"]
    assert any("SEM COMBUSTÍVEL" in t for t in texts)
    assert any("ACABOU A GASOLINA" in t or "dry-run" in t for t in texts)


def test_tkhud_dry_run_marker(fake_tk):
    from safuel.hud import TkHud

    hud = TkHud()
    hud.render(sample_view(dry_run=True))
    texts = [c[2].get("text") or "" for c in hud.canvas.calls if c[0] == "itemconfigure"]
    assert any("dry-run" in t for t in texts)


def test_console_hud_renders_line():
    class Stream:
        def __init__(self):
            self.data = []

        def write(self, text):
            self.data.append(text)

        def flush(self):
            pass

    stream = Stream()
    hud = ConsoleHud(stream=stream)
    hud._render(sample_view())
    output = "".join(stream.data)
    assert "60L" in output
    assert "km/h" in output
    assert "[" in output


def test_make_hud_falls_back_to_console(monkeypatch):
    monkeypatch.setitem(sys.modules, "tkinter", None)  # força falha de import
    hud = make_hud("auto")
    assert isinstance(hud, (ConsoleHud, NullHud))
    assert isinstance(make_hud("none"), NullHud)
    assert isinstance(make_hud("console"), ConsoleHud)
