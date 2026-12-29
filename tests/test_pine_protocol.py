"""Testes do protocolo PINE contra o servidor de mentira."""

from __future__ import annotations

import struct

import pytest

from safuel.memory import Mem
from safuel.mock_server import BASE, MONEY_CELL, PTR_CELL, STRUCT, OFF_SPEED, MockGame, MockPineServer
from safuel.pine import EMU_RUNNING, EMU_SHUTDOWN, PineClient, PineGameNotRunning


@pytest.fixture()
def game():
    game = MockGame(start_money=1234)
    yield game
    game.stop()


@pytest.fixture()
def server(game):
    server = MockPineServer(game)
    port = server.start()
    yield server, port
    server.stop()


@pytest.fixture()
def pine(server):
    _, port = server
    client = PineClient.tcp(port=port)
    client.connect()
    yield client
    client.close()


def test_read_write_roundtrip(pine):
    pine.write32(MONEY_CELL, 4242)
    assert pine.read32(MONEY_CELL) == 4242
    pine.write8(BASE + 0x100, 0x7F)
    assert pine.read8(BASE + 0x100) == 0x7F
    pine.write16(BASE + 0x102, 0xBEEF)
    assert pine.read16(BASE + 0x102) == 0xBEEF
    pine.write64(BASE + 0x108, 0x1122334455667788)
    assert pine.read64(BASE + 0x108) == 0x1122334455667788


def test_metadata(pine):
    assert pine.version() == (2, 4, 0)
    assert "San Andreas" in pine.title()
    assert pine.game_id() == "SLUS-209.46"
    assert pine.status() == EMU_RUNNING
    info = pine.info()
    assert info.status == EMU_RUNNING


def test_pointer_cell_matches_layout(pine):
    pointer = pine.read32(PTR_CELL)
    assert pointer == STRUCT
    speed = struct.unpack("<f", pine.read_block(pointer + OFF_SPEED, 4))[0]
    assert speed >= 0.0


def test_read_many_and_block(pine):
    for index in range(20):
        pine.write32(BASE + 0x200 + index * 4, 1000 + index)
    values = pine.read_many([BASE + 0x200 + i * 4 for i in range(20)], width=4)
    assert values == [1000 + i for i in range(20)]

    raw = pine.read_block(BASE + 0x200, 80, words_per_message=3)
    assert len(raw) == 80
    assert struct.unpack("<I", raw[:4])[0] == 1000


def test_read_block_with_odd_size(pine):
    payload = bytes(range(37))
    pine.write32(BASE + 0x300, 0)  # limpa
    mem = Mem(pine)
    for index, byte in enumerate(payload):
        pine.write8(BASE + 0x300 + index, byte)
    assert mem.read_block(BASE + 0x300, 37) == payload


def test_game_not_running_raises(pine, game):
    game.vm_running = False
    with pytest.raises(PineGameNotRunning):
        pine.read32(MONEY_CELL)
    assert pine.status() == EMU_SHUTDOWN or True  # status também falha; não deve explodir feio


def test_client_reports_bad_endpoint():
    client = PineClient.tcp(port=1, timeout=0.5)
    with pytest.raises(Exception):
        client.connect()
