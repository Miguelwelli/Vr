"""O loop do mod: lê a memória, roda a simulação e aplica os efeitos.

Responsabilidades (uma por camada):

* :class:`Snapshot` / :meth:`FuelMod.poll`  -> traduz memória em números do jogo
* :class:`FuelMod.step`                    -> roda a física e a economia
* :class:`FuelMod` efeitos                 -> escreve na memória (pane seca, reparo)
* HUD                                     -> só mostra (nunca escreve)
"""

from __future__ import annotations

import time
from dataclasses import dataclass, field
from pathlib import Path
from typing import Dict, List, Optional

from .addresses import AddressBook
from .memory import Mem
from .models import profile_for_model
from .physics import (
    FuelSettings,
    VehicleProfile,
    VehicleState,
    describe_fuel_bar,
    fmt_money,
    plan_refuel,
    plan_repair,
    profile_for,
)
from .stations import Station, StationBook

EE_RAM_START = 0x00100000
EE_RAM_END = 0x02000000


@dataclass
class ModConfig:
    """Ajustes de execução (não mudam a física)."""

    rate_hz: float = 20.0
    dry_run: bool = False  # nunca escreve na memória
    auto_refuel: bool = True
    auto_repair: bool = True
    stall_damping: float = 0.90  # fator aplicado à velocidade por tick na pane seca
    forget_after_s: float = 900.0
    verbose: bool = False
    #: onde guardar/retomar o tanque de cada veículo entre sessões
    state_path: Optional[Path] = Path("fuel_state.json")
    profile_override: Optional[str] = None

    @property
    def interval(self) -> float:
        return 1.0 / max(1.0, self.rate_hz)


@dataclass
class Snapshot:
    """Estado do jogo num instante."""

    in_vehicle: bool = False
    pointer: int = 0
    speed_kmh: float = 0.0
    health: float = 1000.0
    x: float = 0.0
    y: float = 0.0
    z: float = 0.0
    money: Optional[float] = None
    model: Optional[int] = None

    @property
    def usable(self) -> bool:
        return self.in_vehicle


@dataclass
class Event:
    """Aviso gerado pelo mod (vai para o HUD)."""

    level: str  # info | warn | error | good
    text: str
    at: float = field(default_factory=time.time)

    def __str__(self) -> str:
        icon = {"info": "·", "warn": "!", "error": "x", "good": "+"}.get(self.level, "·")
        return f"[{icon}] {self.text}"


@dataclass
class HudView:
    """Tudo que o HUD precisa para desenhar um quadro."""

    in_vehicle: bool
    fraction: float
    liters: float
    capacity: float
    speed_kmh: float
    health: float
    max_health: float
    money: Optional[float]
    km_since_service: float
    stalled: bool
    station: Optional[Station]
    message: str = ""
    station_hint: str = ""
    dry_run: bool = False

    @property
    def bar(self) -> str:
        return describe_fuel_bar(self.fraction)


class FuelMod:
    """Sistema de combustível + manutenção."""

    def __init__(
        self,
        mem: Mem,
        book: AddressBook,
        stations: Optional[StationBook] = None,
        settings: Optional[FuelSettings] = None,
        config: Optional[ModConfig] = None,
    ) -> None:
        self.mem = mem
        self.book = book
        self.stations = stations or StationBook()
        self.settings = settings or FuelSettings()
        self.config = config or ModConfig()
        self.states: Dict[int, VehicleState] = {}
        self.events: List[Event] = []
        self.view = HudView(
            in_vehicle=False,
            fraction=0.0,
            liters=0.0,
            capacity=0.0,
            speed_kmh=0.0,
            health=0.0,
            max_health=1000.0,
            money=None,
            km_since_service=0.0,
            stalled=False,
            station=None,
            dry_run=self.config.dry_run,
        )
        self._last_tick: Optional[float] = None
        self._last_seen: Dict[int, float] = {}
        self._restore: Dict[int, dict] = self._load_state()
        self._warned_money = False
        self._message = ""
        self._message_until = 0.0

    # ------------------------------------------------------------------
    # Leitura
    # ------------------------------------------------------------------
    def poll(self) -> Snapshot:
        snap = Snapshot()
        pointer = int(self.book.read_or("player_vehicle", self.mem, 0))
        if not pointer or not (EE_RAM_START <= pointer < EE_RAM_END):
            return snap
        snap.in_vehicle = True
        snap.pointer = pointer
        snap.speed_kmh = float(self.book.read_or("vehicle_speed", self.mem, 0.0))
        snap.health = float(self.book.read_or("vehicle_health", self.mem, 1000.0))
        x = float(self.book.read_or("vehicle_pos", self.mem, 0.0))
        y = float(self.book.read_or("vehicle_pos_y", self.mem, 0.0))
        z = float(self.book.read_or("vehicle_pos_z", self.mem, 0.0))
        # coordenada inválida (NaN/inf) indica endereço errado
        if x == x and abs(x) < 1e6:
            snap.x = x
        if y == y and abs(y) < 1e6:
            snap.y = y
        if z == z and abs(z) < 1e6:
            snap.z = z
        money = self.book.read("player_money", self.mem)
        snap.money = None if money is None else float(money)
        model = self.book.read("vehicle_model", self.mem)
        snap.model = None if model is None else int(model)
        return snap

    # ------------------------------------------------------------------
    # Estado por veículo
    # ------------------------------------------------------------------
    def profile_for_snapshot(self, snap: Snapshot) -> VehicleProfile:
        if self.config.profile_override:
            return profile_for(self.config.profile_override)
        if snap.model is not None:
            profile = profile_for_model(snap.model)
            if profile is not None:
                return profile
        return profile_for("default")

    def state_for(self, snap: Snapshot, now: float) -> VehicleState:
        state = self.states.get(snap.pointer)
        created = state is None
        if state is None:
            profile = self.profile_for_snapshot(snap)
            state = VehicleState(key=snap.pointer, profile=profile)
            # carro encontrado já danificado: começa com tanque parcial
            self.states[snap.pointer] = state
            if self.config.verbose:
                self._emit("info", f"veículo novo: {profile.label} ({profile.tank_liters:.0f} L)")
        self._last_seen[snap.pointer] = now
        if created:
            saved = self._restore.pop(snap.pointer, None)
            if saved:
                state.liters = max(0.0, min(state.capacity, float(saved.get("liters", state.capacity))))
                state.km_since_service = float(saved.get("km_since_service", 0.0))
                state.total_km = float(saved.get("total_km", 0.0))
            else:
                # veículos que aparecem no mapa vêm com o tanque cheio
                state.liters = state.capacity
        return state

    def _load_state(self) -> Dict[int, dict]:
        path = self.config.state_path
        if not path or not Path(path).exists():
            return {}
        try:
            import json

            raw = json.loads(Path(path).read_text(encoding="utf-8"))
        except (OSError, ValueError):
            return {}
        restored: Dict[int, dict] = {}
        for key, data in (raw or {}).items():
            try:
                restored[int(str(key), 0)] = dict(data)
            except (TypeError, ValueError):
                continue
        if restored and self.config.verbose:
            print(f"retomando {len(restored)} veículo(s) de {path}")
        return restored

    def _forget_stale(self, now: float) -> None:
        limit = self.config.forget_after_s
        if limit <= 0:
            return
        stale = [k for k, t in self._last_seen.items() if now - t > limit]
        for key in stale:
            self.states.pop(key, None)
            self._last_seen.pop(key, None)

    # ------------------------------------------------------------------
    # Efeitos na memória
    # ------------------------------------------------------------------
    def _apply_stall(self, snap: Snapshot, state: VehicleState) -> None:
        """Pane seca: corta o motor / freia o carro na memória."""
        if self.config.dry_run or not self.settings.panic_engine_cut:
            return
        if self.book.has("engine_on"):
            try:
                self.book.write("engine_on", self.mem, 0)
            except Exception:  # memória pode mudar de lugar ao trocar de carro
                pass
        else:
            # sem o campo do motor: amortece a velocidade (sensação de motor morto)
            new_speed = snap.speed_kmh * self.config.stall_damping
            if abs(new_speed) > 0.01:
                try:
                    self.book.write("vehicle_speed", self.mem, new_speed)
                except Exception:
                    pass

    def _spend_money(self, snap: Snapshot, cost: float) -> bool:
        if cost <= 0:
            return True
        if snap.money is None:
            if not self._warned_money:
                self._warned_money = True
                self._emit("info", "player_money não calibrado: abastecimento é grátis")
            return True
        if snap.money + 1e-6 < cost:
            return False
        if self.config.dry_run:
            snap.money -= cost
            return True
        try:
            self.book.write("player_money", self.mem, int(round(snap.money - cost)))
        except Exception as exc:
            self._emit("error", f"não consegui debitar o dinheiro: {exc}")
            return False
        snap.money -= cost
        return True

    # ------------------------------------------------------------------
    # Posto / oficina
    # ------------------------------------------------------------------
    def _handle_station(self, snap: Snapshot, state: VehicleState) -> List[Event]:
        events: List[Event] = []
        station = self.stations.in_range(snap.x, snap.y)
        if station is None:
            return events
        stopped = abs(snap.speed_kmh) <= self.settings.station_speed_limit_kmh

        # abastecer
        if station.sells_fuel and self.config.auto_refuel and stopped and state.free_space() > 0.05:
            plan = plan_refuel(state, snap.money if snap.money is not None else 1e12, self.settings)
            if plan.liters > 0.05:
                if self._spend_money(snap, plan.cost):
                    added = state.refuel(plan.liters)
                    events.append(
                        Event(
                            "good",
                            f"{station.name}: +{added:.1f} L "
                            f"({fmt_money(plan.cost)}) — tanque {state.fraction*100:.0f}%",
                        )
                    )
            elif not plan.affordable and state.free_space() > 1.0:
                events.append(Event("warn", f"sem dinheiro para abastecer em {station.name}"))

        # oficina
        if station.repairs and self.config.auto_repair and stopped:
            plan = plan_repair(
                snap.health,
                state.profile.max_health,
                snap.money if snap.money is not None else 1e12,
                self.settings,
            )
            if plan.health_gain > 1.0:
                if self._spend_money(snap, plan.cost):
                    target = plan.target_health
                    if not self.config.dry_run:
                        try:
                            self.book.write("vehicle_health", self.mem, target)
                        except Exception as exc:
                            events.append(Event("error", f"falha ao reparar: {exc}"))
                    state.service()
                    events.append(
                        Event(
                            "good",
                            f"{station.name}: reparo +{plan.health_gain:.0f} "
                            f"({fmt_money(plan.cost)}) e revisão feita",
                        )
                    )
                    snap.health = target
            elif plan.affordable is False and snap.health < state.profile.max_health - 20:
                events.append(Event("warn", f"sem dinheiro para o reparo em {station.name}"))
        return events

    # ------------------------------------------------------------------
    # Um quadro
    # ------------------------------------------------------------------
    def step(self, now: Optional[float] = None) -> List[Event]:
        now = time.monotonic() if now is None else now
        dt = self.config.interval if self._last_tick is None else max(0.0, now - self._last_tick)
        # proteção contra travadas/savestates: nunca simula mais de 1 s de uma vez
        dt = min(dt, 1.0)
        self._last_tick = now
        self.events = []

        try:
            snap = self.poll()
        except Exception as exc:  # emulador fechou, jogo caiu, endereço inválido...
            self._emit("error", f"falha ao ler a memória: {exc}")
            self.view.in_vehicle = False
            self.view.message = "sem conexão com o jogo"
            return self.events

        if not snap.in_vehicle:
            self.view = HudView(
                in_vehicle=False,
                fraction=0.0,
                liters=0.0,
                capacity=0.0,
                speed_kmh=0.0,
                health=0.0,
                max_health=1000.0,
                money=snap.money,
                km_since_service=0.0,
                stalled=False,
                station=None,
                message="a pé — pegue um carro",
                dry_run=self.config.dry_run,
            )
            self._forget_stale(now)
            return self.events

        state = self.state_for(snap, now)
        accel = 0.0
        if dt > 0:
            accel = (snap.speed_kmh - state.last_speed) / dt
        result = state.step(dt, snap.speed_kmh, accel, self.settings, engine_on=not state.stalled)

        if result.just_emptied:
            self._emit("error", "ACABOU A GASOLINA! O carro vai morrer — chame alguém ou empurre.")
        if result.low_fuel and not state.warned_low:
            state.warned_low = True
            self._emit(
                "warn",
                f"combustível na reserva ({state.fraction*100:.0f}%) — procure um posto",
            )

        station_events = self._handle_station(snap, state)
        for event in station_events:
            self.events.append(event)

        if state.stalled:
            self._apply_stall(snap, state)

        station = self.stations.in_range(snap.x, snap.y)
        hint = ""
        if station is not None:
            hint = "fique parado para abastecer/oficina"
        else:
            nearest = self.stations.nearest(snap.x, snap.y)
            if nearest is not None and len(self.stations):
                hint = f"posto mais perto: {nearest.distance_to(snap.x, snap.y):.0f} m"
        self.view = HudView(
            in_vehicle=True,
            fraction=state.fraction,
            liters=state.liters,
            capacity=state.capacity,
            speed_kmh=snap.speed_kmh,
            health=snap.health,
            max_health=state.profile.max_health,
            money=snap.money,
            km_since_service=state.km_since_service,
            stalled=state.stalled,
            station=station,
            message=self._current_message(now),
            station_hint=hint,
            dry_run=self.config.dry_run,
        )
        return self.events

    # ------------------------------------------------------------------
    def run(self, hud=None, max_steps: Optional[int] = None) -> None:
        """Roda o loop, opcionalmente a partir do HUD (que controla o relógio)."""
        from .hud import ConsoleHud

        hud = hud if hud is not None else ConsoleHud()
        hud.run(self, max_steps=max_steps)

    # ------------------------------------------------------------------
    def _current_message(self, now: float) -> str:
        if now <= self._message_until:
            return self._message
        return ""

    def _emit(self, level: str, text: str) -> None:
        event = Event(level, text)
        self.events.append(event)
        self._message = text
        self._message_until = time.monotonic() + 4.0
        if self.config.verbose:
            print(event)
