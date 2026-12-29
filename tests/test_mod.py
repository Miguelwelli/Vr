"""Teste de integração: FuelMod contra o jogo simulado (memória real, via PINE)."""

from __future__ import annotations

import pytest

from safuel.memory import Mem
from safuel.mock_server import (
    MONEY_CELL,
    OFF_ENGINE,
    OFF_HEALTH,
    OFF_POS,
    OFF_SPEED,
    STRUCT,
    MockGame,
    MockPineServer,
)
from safuel.mod import FuelMod, ModConfig
from safuel.physics import FuelSettings
from safuel.pine import PineClient


@pytest.fixture()
def rig():
    game = MockGame(start_money=10_000, health=1000.0)
    game.stop()  # sem thread: controlamos o tempo manualmente
    server = MockPineServer(game)
    port = server.start()
    client = PineClient.tcp(port=port)
    client.connect()
    mem = Mem(client)
    yield game, mem
    client.close()
    server.stop()


def build_mod(mem, game, **config) -> FuelMod:
    config.setdefault("rate_hz", 20.0)
    mod = FuelMod(
        mem,
        game.address_book(),
        game.station_book(),
        FuelSettings(price_per_liter=6.0, repair_price_per_health=2.0),
        ModConfig(**config),
    )
    return mod


def drive(mem, speed: float, x: float = 500.0, y: float = 500.0, health: float = 1000.0) -> None:
    mem.write(STRUCT + OFF_SPEED, speed, "f32")
    mem.write(STRUCT + OFF_POS, x, "f32")
    mem.write(STRUCT + OFF_POS + 4, y, "f32")
    mem.write(STRUCT + OFF_HEALTH, health, "f32")


def run_steps(mod, steps: int, dt: float = 0.05, start: float = 0.0) -> float:
    now = start
    for _ in range(steps):
        now += dt
        mod.step(now=now)
    return now


def test_poll_detects_vehicle(rig):
    game, mem = rig
    mod = build_mod(mem, game)
    snap = mod.poll()
    assert snap.in_vehicle
    assert snap.pointer == STRUCT
    assert snap.money == pytest.approx(10_000)


def test_fuel_drops_while_driving(rig):
    game, mem = rig
    mod = build_mod(mem, game)
    drive(mem, speed=60.0)
    run_steps(mod, 1)  # primeiro quadro cria o estado com o tanque cheio
    state = mod.states[STRUCT]
    assert state.liters > state.capacity * 0.999  # começou cheio
    run_steps(mod, 200, start=1.0)  # ~10 s a 60 km/h
    assert state.liters < state.capacity - 0.01
    assert mod.view.speed_kmh == pytest.approx(60.0)
    assert state.total_km > 0.1


def test_acceleration_burns_more(rig):
    """Mesmo tempo, mesma velocidade final: acelerando gasta mais que em cruzeiro."""
    game, mem = rig
    accel_mod = build_mod(mem, game)
    now = 0.0
    for step in range(20):  # 0 -> 60 km/h em 1 s
        now += 0.05
        mem.write(STRUCT + OFF_SPEED, step * 3.0, "f32")
        accel_mod.step(now=now)
    accel_used = accel_mod.states[STRUCT].capacity - accel_mod.states[STRUCT].liters

    other_game, other_mem = rig
    cruise_mod = build_mod(other_mem, other_game)
    drive(other_mem, speed=45.0)  # velocidade média parecida, sem aceleração
    run_steps(cruise_mod, 20)
    cruise_used = cruise_mod.states[STRUCT].capacity - cruise_mod.states[STRUCT].liters
    assert accel_used > cruise_used


def test_empty_tank_kills_engine(rig):
    game, mem = rig
    mod = build_mod(mem, game)
    mod.settings.time_scale = 400.0
    drive(mem, speed=90.0)
    run_steps(mod, 1)
    mod.states[STRUCT].liters = 0.4  # quase vazio: esvazia em poucos quadros
    run_steps(mod, 40, start=1.0)
    state = mod.states[STRUCT]
    assert state.liters == 0.0
    assert mem.read(STRUCT + OFF_ENGINE, "u8") == 0  # pane seca aplicada na memória
    assert any("ACABOU A GASOLINA" in str(event) for event in mod.events) or state.stalled


def test_dry_run_never_writes(rig):
    game, mem = rig
    mod = build_mod(mem, game, dry_run=True)
    mod.settings.time_scale = 400.0
    drive(mem, speed=90.0)
    run_steps(mod, 1)
    mod.states[STRUCT].liters = 0.4
    run_steps(mod, 40, start=1.0)
    assert mod.states[STRUCT].liters == 0.0
    assert mem.read(STRUCT + OFF_ENGINE, "u8") == 1  # não mexeu no motor


def test_refuel_at_station_costs_money(rig):
    game, mem = rig
    mod = build_mod(mem, game)
    drive(mem, speed=0.0, x=0.0, y=0.0)
    run_steps(mod, 1)
    state = mod.states[STRUCT]
    state.liters = 5.0
    money_before = mem.read(MONEY_CELL, "i32")
    run_steps(mod, 3, start=1.0)
    assert state.liters > 5.0
    assert mem.read(MONEY_CELL, "i32") < money_before
    assert mod.view.station is not None


def test_refuel_denied_without_money(rig):
    game, mem = rig
    mod = build_mod(mem, game)
    drive(mem, speed=0.0, x=0.0, y=0.0)
    mem.write(MONEY_CELL, 0, "i32")
    run_steps(mod, 1)
    state = mod.states[STRUCT]
    state.liters = 3.0
    run_steps(mod, 3, start=1.0)
    assert state.liters == pytest.approx(3.0, abs=0.01)


def test_repair_at_station_writes_health(rig):
    game, mem = rig
    mod = build_mod(mem, game)
    drive(mem, speed=0.0, x=0.0, y=0.0, health=500.0)
    run_steps(mod, 1)
    mod.states[STRUCT].liters = mod.states[STRUCT].capacity  # tanque cheio: só reparo
    money_before = mem.read(MONEY_CELL, "i32")
    mem.write(STRUCT + OFF_HEALTH, 500.0, "f32")  # garante vida baixa antes do reparo
    run_steps(mod, 3, start=1.0)
    assert mem.read(STRUCT + OFF_HEALTH, "f32") > 500.0
    assert mem.read(MONEY_CELL, "i32") < money_before
    assert mod.states[STRUCT].km_since_service == 0.0


def test_on_foot_does_not_crash(rig):
    game, mem = rig
    mod = build_mod(mem, game)
    mem.write(0x00200000, 0, "u32")  # célula do ponteiro zero = a pé
    events = mod.step(now=1.0)
    assert mod.view.in_vehicle is False
    assert "a pé" in mod.view.message
    assert events == []


def test_fuel_state_persists_between_sessions(rig, tmp_path):
    from safuel.cli import save_fuel_state

    game, mem = rig
    state_file = tmp_path / "fuel_state.json"
    mod = build_mod(mem, game, state_path=state_file)
    drive(mem, speed=60.0)
    run_steps(mod, 1)
    mod.states[STRUCT].liters = 17.5
    mod.states[STRUCT].km_since_service = 42.0
    save_fuel_state(mod)
    assert state_file.exists()

    # nova sessão: o carro é reconhecido pelo ponteiro e retoma o tanque
    mem.write(0x00200000, 0, "u32")
    mod2 = build_mod(mem, game, state_path=state_file)
    mem.write(0x00200000, STRUCT, "u32")
    drive(mem, speed=0.0, x=900.0, y=900.0)
    mod2.step(now=1.0)
    state = mod2.states[STRUCT]
    assert state.liters == pytest.approx(17.5, abs=0.2)
    assert state.km_since_service == pytest.approx(42.0, abs=0.1)
