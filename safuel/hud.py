"""HUD do mod: janela flutuante (Tk) ou console.

O PCSX2 não expõe desenho na tela do jogo pelo PINE, então o "medidor de
combustível" é uma janelinha *always-on-top* por cima do emulador. No console
(modo ``--no-hud``) sai uma linha de texto atualizada no lugar.
"""

from __future__ import annotations

import sys
import time
from typing import Optional

from .physics import describe_fuel_bar, fmt_money


class BaseHud:
    """Interface comum de HUD."""

    def run(self, mod, max_steps: Optional[int] = None) -> None:  # pragma: no cover
        raise NotImplementedError

    def close(self) -> None:
        pass


class NullHud(BaseHud):
    """Roda o mod sem imprimir nada (usado em testes/benchmark)."""

    def run(self, mod, max_steps: Optional[int] = None) -> None:
        steps = 0
        interval = mod.config.interval
        try:
            while max_steps is None or steps < max_steps:
                mod.step()
                steps += 1
                time.sleep(interval)
        except KeyboardInterrupt:
            pass


class ConsoleHud(BaseHud):
    """Uma linha de status reescrita no terminal."""

    def __init__(self, stream=None, refresh_hz: float = 4.0) -> None:
        self.stream = stream or sys.stdout
        self._interval = 1.0 / max(0.5, refresh_hz)
        self._last_draw = 0.0

    def run(self, mod, max_steps: Optional[int] = None) -> None:
        steps = 0
        interval = mod.config.interval
        self.stream.write("safuel — Ctrl+C para sair\n")
        try:
            while max_steps is None or steps < max_steps:
                events = mod.step()
                self._print_events(events)
                now = time.monotonic()
                if now - self._last_draw >= self._interval:
                    self._last_draw = now
                    self._render(mod.view)
                steps += 1
                time.sleep(interval)
        except KeyboardInterrupt:
            pass
        finally:
            self.stream.write("\n")
            if mod.config.verbose and mod.states:
                for state in mod.states.values():
                    self.stream.write(f"  veículo 0x{state.key:08X}: {state.summary()}\n")

    def _print_events(self, events) -> None:
        for event in events or ():
            self.stream.write("\r" + " " * 100 + "\r")
            self.stream.write(f"{event}\n")

    def _render(self, view) -> None:
        if not view.in_vehicle:
            line = "  a pé — pegue um carro para começar"
        else:
            tank = describe_fuel_bar(view.fraction, 24)
            money = "" if view.money is None else f"  {fmt_money(view.money)}"
            state = "  SEM COMBUSTÍVEL" if view.stalled else ""
            station = f"  [{view.station.name}]" if view.station else ""
            line = (
                f"  {tank} {view.fraction*100:3.0f}% "
                f"{view.liters:5.1f}/{view.capacity:.0f}L "
                f"{view.speed_kmh:5.1f}km/h "
                f"vida {view.health:4.0f}"
                f"{money}{station}{state}"
            )
        self.stream.write("\r" + line.ljust(98)[:98])
        self.stream.flush()


class TkHud(BaseHud):
    """Janela flutuante com o medidor (arraste com o mouse, ESC para sair)."""

    WIDTH = 320
    HEIGHT = 132
    BG = "#12141a"
    FG = "#e8e8e8"
    DIM = "#8b93a7"

    def __init__(self, alpha: float = 0.86, topmost: bool = True, scale: float = 1.0) -> None:
        import tkinter as tk  # import tardio: no modo console o Tk pode não existir

        self._tk = tk
        self.root = tk.Tk()
        self.root.title("safuel")
        self.root.overrideredirect(True)
        self.root.attributes("-alpha", float(alpha))
        if topmost:
            try:
                self.root.attributes("-topmost", True)
            except Exception:
                pass
        width = int(self.WIDTH * scale)
        height = int(self.HEIGHT * scale)
        self.root.geometry(f"{width}x{height}+40+80")
        self.root.configure(bg=self.BG)
        self.canvas = tk.Canvas(
            self.root, width=width, height=height, bg=self.BG, highlightthickness=0
        )
        self.canvas.pack(fill="both", expand=True)
        self.width = width
        self.height = height
        self._running = True
        self._drag = (0, 0)

        self.canvas.bind("<Button-1>", self._start_drag)
        self.canvas.bind("<B1-Motion>", self._drag_move)
        self.root.bind("<Escape>", lambda _e: self._quit())
        self.canvas.bind("<Double-Button-1>", lambda _e: self._quit())
        self._draw_static()

    # -- janela -------------------------------------------------------------
    def _start_drag(self, event) -> None:
        self._drag = (event.x, event.y)

    def _drag_move(self, event) -> None:
        x = self.root.winfo_x() + event.x - self._drag[0]
        y = self.root.winfo_y() + event.y - self._drag[1]
        self.root.geometry(f"+{x}+{y}")

    def _quit(self) -> None:
        self._running = False
        try:
            self.root.destroy()
        except Exception:
            pass

    def _draw_static(self) -> None:
        c = self.canvas
        pad = 14
        c.create_text(
            pad, 12, anchor="nw", text="COMBUSTÍVEL", fill=self.DIM,
            font=("Segoe UI", 9, "bold"),
        )
        self._bar_bg = c.create_rectangle(
            pad, 30, self.width - pad, 52, fill="#20242e", outline=""
        )
        self._bar = c.create_rectangle(pad, 30, pad, 52, fill="#3ddc84", outline="")
        self._pct = c.create_text(
            pad, 58, anchor="nw", text="--%", fill=self.FG, font=("Consolas", 20, "bold")
        )
        self._info = c.create_text(
            self.width - pad, 60, anchor="ne", text="", fill=self.DIM, justify="right",
            font=("Consolas", 9),
        )
        self._hint = c.create_text(
            pad, 96, anchor="nw", text="", fill="#c9d1e1", font=("Segoe UI", 8),
            width=self.width - 2 * pad,
        )
        self._msg = c.create_text(
            pad, self.height - 10, anchor="sw", text="", fill="#ffd166",
            font=("Segoe UI", 8, "bold"), width=self.width - 2 * pad,
        )

    # -- loop ---------------------------------------------------------------
    def run(self, mod, max_steps: Optional[int] = None) -> None:
        interval = max(30, int(mod.config.interval * 1000))
        state = {"steps": 0}

        def tick() -> None:
            if not self._running:
                return
            try:
                mod.step()
            except Exception as exc:  # nunca derruba o HUD por erro do mod
                self._show_error(exc)
            self.render(mod.view)
            state["steps"] += 1
            if max_steps is not None and state["steps"] >= max_steps:
                self._quit()
                return
            self.root.after(interval, tick)

        self.root.after(interval, tick)
        try:
            self.root.mainloop()
        finally:
            self._running = False

    def _show_error(self, exc: Exception) -> None:
        self.canvas.itemconfigure(self._msg, text=f"erro: {exc}", fill="#ff6b6b")

    # -- desenho ------------------------------------------------------------
    def render(self, view) -> None:
        c = self.canvas
        if not view.in_vehicle:
            c.itemconfigure(self._bar, x2=14)
            c.itemconfigure(self._pct, text="--", fill=self.DIM)
            c.itemconfigure(self._info, text="a pé")
            c.itemconfigure(self._hint, text="pegue um carro para começar")
            c.itemconfigure(self._msg, text="")
            return
        color = "#3ddc84" if view.fraction > 0.4 else "#ffd166" if view.fraction > 0.12 else "#ff5d5d"
        pad = 14
        span = (self.width - pad) - pad
        c.coords(self._bar, pad, 30, pad + max(0.0, span * view.fraction), 52)
        c.itemconfigure(self._bar, fill=color)
        c.itemconfigure(
            self._pct,
            text=f"{view.fraction*100:.0f}%",
            fill=color if view.fraction > 0.12 else "#ff5d5d",
        )
        money = "--" if view.money is None else fmt_money(view.money)
        c.itemconfigure(
            self._info,
            text=(
                f"{view.liters:.1f}/{view.capacity:.0f} L\n"
                f"{view.speed_kmh:.0f} km/h   {money}\n"
                f"vida {view.health:.0f}/{view.max_health:.0f}"
            ),
        )
        if view.stalled:
            hint = "SEM COMBUSTÍVEL — o carro morreu"
        elif view.station is not None:
            hint = f"no {view.station.name}: pare para abastecer/reparar"
        else:
            hint = view.station_hint
        c.itemconfigure(self._hint, text=hint)
        message = view.message
        if view.dry_run:
            message = (message + "   [dry-run]").strip()
        c.itemconfigure(self._msg, text=message)


def make_hud(kind: str = "auto", **kwargs) -> BaseHud:
    """``auto`` usa a janela Tk quando possível, senão cai no console."""
    if kind in ("none", "null"):
        return NullHud()
    if kind in ("console", "text"):
        return ConsoleHud()
    if kind in ("window", "tk"):
        try:
            return TkHud(**kwargs)
        except Exception as exc:  # sem tkinter ou sem tela
            print(f"[!] não consegui abrir a janela do HUD ({exc}); usando o console")
            return ConsoleHud()
    try:
        import tkinter  # noqa: F401
        import os

        if os.name != "nt" and not os.environ.get("DISPLAY") and not os.environ.get("WAYLAND_DISPLAY"):
            raise RuntimeError("sem ambiente gráfico")
        return TkHud(**kwargs)
    except Exception:
        return ConsoleHud()
