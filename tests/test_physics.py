"""Testes da física do combustível e da economia (sem memória)."""

from __future__ import annotations

import pytest

from safuel.physics import (
    FuelSettings,
    VehicleState,
    describe_fuel_bar,
    plan_refuel,
    plan_repair,
    profile_for,
)

SETTINGS = FuelSettings()


def make_state(kind: str = "sedan", liters: float | None = None) -> VehicleState:
    profile = profile_for(kind)
    state = VehicleState(key=1, profile=profile)
    if liters is not None:
        state.liters = liters
    return state


def test_idle_consumes_something_but_little():
    state = make_state()
    before = state.liters
    result = state.step(60.0, 0.0, 0.0, SETTINGS)
    spent = before - state.liters
    assert spent > 0
    # 1 minuto parado com motor ligado gasta menos de 0.5 L num sedã
    assert spent < 0.5
    assert result.liters_used == pytest.approx(spent)


def test_faster_is_thirstier():
    slow = make_state(liters=40.0)
    fast = make_state(liters=40.0)
    slow.step(60.0, 30.0, 0.0, SETTINGS)
    fast.step(60.0, 120.0, 0.0, SETTINGS)
    assert (40.0 - fast.liters) > (40.0 - slow.liters) * 2


def test_acceleration_costs_more_than_cruising():
    cruise = make_state(liters=40.0)
    floor_it = make_state(liters=40.0)
    cruise.step(10.0, 60.0, 0.0, SETTINGS)
    floor_it.step(10.0, 60.0, 25.0, SETTINGS)  # 0 a 90 km/h em 10 s
    assert floor_it.liters < cruise.liters


def test_braking_engine_uses_less():
    cruise = make_state(liters=40.0)
    braking = make_state(liters=40.0)
    cruise.step(5.0, 50.0, 0.0, SETTINGS)
    braking.step(5.0, 50.0, -6.0, SETTINGS)
    assert braking.liters > cruise.liters  # gastou menos => sobrou mais


def test_tank_never_goes_negative_and_reports_empty():
    state = make_state(liters=0.05)
    result = state.step(60.0, 100.0, 15.0, SETTINGS)
    assert state.liters == 0.0
    assert result.empty
    assert result.just_emptied
    second = state.step(1.0, 20.0, 0.0, SETTINGS)
    assert second.empty and not second.just_emptied


def test_engine_off_does_not_burn_fuel():
    state = make_state(liters=30.0)
    state.step(30.0, 80.0, 0.0, SETTINGS, engine_on=False)
    assert state.liters == pytest.approx(30.0)


def test_wear_increases_consumption_and_resets_with_service():
    worn = make_state(liters=40.0)
    fresh = make_state(liters=40.0)
    worn.km_since_service = SETTINGS.service_interval_km  # 100% desgastado
    fresh.step(30.0, 60.0, 0.0, SETTINGS)
    worn.step(30.0, 60.0, 0.0, SETTINGS)
    assert worn.liters < fresh.liters
    worn.service()
    assert worn.km_since_service == 0.0


def test_km_accumulates():
    state = make_state()
    state.step(3600.0, 100.0, 0.0, SETTINGS)  # 1 h teórica
    # dt limitado só no mod; aqui a física aceita
    assert state.total_km == pytest.approx(100.0, rel=0.01)
    assert state.km_since_service == pytest.approx(100.0, rel=0.01)


def test_refuel_limits_and_never_overfills():
    state = make_state(liters=40.0)
    added = state.refuel(100.0)
    assert added == pytest.approx(state.profile.tank_liters - 40.0, rel=0.01)
    assert state.liters == pytest.approx(state.profile.tank_liters)
    assert state.refuel(10.0) == 0.0


def test_refuel_clears_stall():
    state = make_state(liters=0.0)
    state.step(1.0, 0.0, 0.0, SETTINGS)
    assert state.stalled
    state.refuel(5.0)
    assert not state.stalled


def test_plan_refuel_respects_money():
    state = make_state(liters=10.0)
    settings = FuelSettings(price_per_liter=10.0)
    plan = plan_refuel(state, money=100.0, settings=settings)
    assert plan.liters == pytest.approx(10.0)  # $100 / $10 por litro
    assert plan.cost == pytest.approx(100.0)
    assert not plan.affordable

    plan = plan_refuel(state, money=10_000.0, settings=settings)
    assert plan.affordable
    assert plan.liters == pytest.approx(state.free_space())


def test_plan_refuel_without_money_stays_put():
    state = make_state(liters=10.0)
    plan = plan_refuel(state, money=0.0, settings=FuelSettings(price_per_liter=6.0))
    assert plan.empty and not plan.affordable


def test_plan_repair_partial_and_full():
    settings = FuelSettings(repair_price_per_health=2.0)
    damaged = 600.0
    plan = plan_repair(damaged, 1000.0, money=100.0, settings=settings)
    assert plan.health_gain == pytest.approx(50.0)
    assert plan.target_health == pytest.approx(650.0)
    assert not plan.affordable

    plan = plan_repair(damaged, 1000.0, money=10_000.0, settings=settings)
    assert plan.target_health == pytest.approx(1000.0)
    assert plan.cost == pytest.approx(400.0 * 2.0)


def test_plan_repair_when_perfect():
    plan = plan_repair(1000.0, 1000.0, money=500.0, settings=SETTINGS)
    assert plan.empty


def test_fraction_and_bar():
    state = make_state(liters=30.0)
    assert 0.4 < state.fraction < 0.6
    bar = describe_fuel_bar(0.5, 10)
    assert bar == "[#####.....]"


def test_time_scale_shortens_tank():
    slow = make_state(liters=40.0)
    fast = make_state(liters=40.0)
    slow.step(30.0, 60.0, 0.0, FuelSettings(time_scale=1.0))
    fast.step(30.0, 60.0, 0.0, FuelSettings(time_scale=5.0))
    assert fast.liters < slow.liters


def test_unknown_profile_falls_back():
    assert profile_for("foguete").kind == "default"
