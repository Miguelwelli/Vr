"""Testes do scanner de memória e do fluxo de calibração."""

from __future__ import annotations

import pytest

from safuel.memory import Mem
from safuel.mock_server import (
    BASE,
    MONEY_CELL,
    OFF_HEALTH,
    OFF_MODEL,
    PTR_CELL,
    STRUCT,
    MockGame,
    MockPineServer,
)
from safuel.pine import PineClient
from safuel.scan import Narrower, find_pointer_to


@pytest.fixture()
def world():
    game = MockGame(start_money=7777, health=1000.0)
    server = MockPineServer(game)
    port = server.start()
    client = PineClient.tcp(port=port)
    client.connect()
    mem = Mem(client)
    yield game, mem
    client.close()
    server.stop()


def test_scan_finds_known_float(world):
    game, mem = world
    # janela pequena para o teste ser rápido
    start = BASE + 0x100000
    end = start + 0x1000
    game._set(start + 0x40, "f32", 1000.0)
    narrower = Narrower.search(mem, "f32", start, end, equal=1000.0)
    assert start + 0x40 in narrower.addresses


def test_narrow_by_decrease(world):
    game, mem = world
    start = BASE + 0x100000
    end = start + 0x800
    game._set(start + 0x10, "f32", 1000.0)
    game._set(start + 0x20, "f32", 1000.0)
    narrower = Narrower.search(mem, "f32", start, end, equal=1000.0)
    assert len(narrower) == 2
    game._set(start + 0x10, "f32", 900.0)  # só esse caiu
    narrower.filter(changed=True)
    assert narrower.addresses == [start + 0x10]


def test_narrow_unchanged_keeps_stable_value(world):
    game, mem = world
    start = BASE + 0x100000
    end = start + 0x800
    game._set(start + 0x30, "f32", 500.0)
    game._set(start + 0x34, "f32", 500.0)
    narrower = Narrower.search(mem, "f32", start, end, equal=500.0)
    game._set(start + 0x30, "f32", 501.0)
    narrower.filter(changed=False)
    assert narrower.addresses == [start + 0x34]


def test_scan_reads_the_mock_game_vehicle(world):
    game, mem = world
    narrower = Narrower.search(
        mem, "f32", STRUCT + OFF_HEALTH, STRUCT + OFF_HEALTH + 4, equal=1000.0
    )
    assert STRUCT + OFF_HEALTH in narrower.addresses


def test_find_pointer_to(world):
    game, mem = world
    hits = find_pointer_to(mem, STRUCT, PTR_CELL - 0x1000, PTR_CELL + 0x1000)
    assert PTR_CELL in hits


def test_window_scan_around_pointer(world):
    game, mem = world
    pointer = mem.read(PTR_CELL, "u32")
    narrower = Narrower.search(
        mem, "f32", pointer - 0x200, pointer + 0x200, equal=1000.0
    )
    assert pointer + OFF_HEALTH in narrower.addresses


def test_money_recipe_scan(world):
    """Simula a receita 'money': busca pelo valor exato e depois por quem diminuiu."""
    game, mem = world
    narrower = Narrower.search(mem, "i32", BASE, BASE + 0x300000, equal=7777)
    assert MONEY_CELL in narrower.addresses
    game._set(MONEY_CELL, "i32", 7000)
    narrower.filter(decreased=True)
    assert MONEY_CELL in narrower.addresses


def test_model_cell_is_readable(world):
    game, mem = world
    pointer = mem.read(PTR_CELL, "u32")
    assert mem.read(pointer + OFF_MODEL, "u16") == 405
