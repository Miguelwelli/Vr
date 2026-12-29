"""Testes da CLI (com o servidor PINE de mentira no lugar do PCSX2)."""

from __future__ import annotations

import builtins
import json

import pytest

from safuel import cli
from safuel.mock_server import MONEY_CELL, MockGame, MockPineServer
from safuel.stations import StationBook


@pytest.fixture()
def live():
    game = MockGame(start_money=7777)
    server = MockPineServer(game)
    port = server.start()
    yield game, port
    server.stop()


@pytest.fixture()
def workdir(tmp_path, monkeypatch):
    monkeypatch.chdir(tmp_path)
    return tmp_path


def test_doctor_without_emulator(workdir):
    rc = cli.main(["doctor", "--socket", "/tmp/nao-existe.sock"])
    assert rc == 2


def test_doctor_live(live, workdir):
    game, port = live
    rc = cli.main(["doctor", "--port", str(port)])
    assert rc == 1  # conecta, mas ainda não há endereços calibrados


def test_read_and_write(live, workdir):
    game, port = live
    assert cli.main(["read", hex(MONEY_CELL), "--type", "i32", "--port", str(port)]) == 0
    assert cli.main(["write", hex(MONEY_CELL), "1234", "--type", "i32", "--port", str(port)]) == 0
    assert game._get(MONEY_CELL, "i32") == 1234


def test_scan_finds_money(live, workdir, capsys):
    game, port = live
    rc = cli.main(["scan", "--kind", "i32", "--equal", "7777", "--port", str(port)])
    assert rc == 0
    out = capsys.readouterr().out
    assert "candidato" in out


def test_station_add_list_remove(workdir, capsys):
    assert cli.main(["station", "add", "Posto_Teste", "0", "0", "--radius", "15"]) == 0
    book = StationBook.load(workdir / "stations.json")
    assert len(book) == 1
    assert book.stations[0].name == "Posto_Teste"
    assert cli.main(["station", "list"]) == 0
    assert "Posto_Teste" in capsys.readouterr().out
    assert cli.main(["station", "remove", "Posto_Teste"]) == 0
    assert len(StationBook.load(workdir / "stations.json")) == 0


def test_station_add_duplicate_needs_replace(workdir):
    assert cli.main(["station", "add", "P", "1", "2"]) == 0
    assert cli.main(["station", "add", "P", "3", "4"]) == 1
    assert cli.main(["station", "add", "P", "3", "4", "--replace"]) == 0
    book = StationBook.load(workdir / "stations.json")
    assert book.stations[0].x == 3.0


def test_calibrate_money_end_to_end(live, workdir, monkeypatch, capsys):
    """Simula o jogador digitando o dinheiro e escolhendo o candidato."""
    game, port = live
    answers = iter(["7777", "", "", "0"])  # valor, 2 passos, escolhe o 1º candidato
    state = {"n": 0}

    def fake_input(prompt=""):
        state["n"] += 1
        if state["n"] > 1:  # depois da 1ª varredura o CJ gasta dinheiro
            game._set(MONEY_CELL, "i32", 7000 if state["n"] == 2 else 6500)
        return next(answers)

    monkeypatch.setattr(builtins, "input", fake_input)
    rc = cli.main(["calibrate", "money", "--port", str(port)])
    assert rc == 0
    book = json.loads((workdir / "addresses.json").read_text())
    assert "player_money" in book["fields"]
    assert book["fields"]["player_money"]["type"] == "i32"


def test_run_refuses_without_addresses(live, workdir):
    game, port = live
    rc = cli.main(["run", "--port", str(port), "--hud", "none"])
    assert rc == 1


def test_run_works_with_mock_book(live, workdir, capsys):
    game, port = live
    book = game.address_book()
    book.save(workdir / "addresses.json")
    game.station_book().save(workdir / "stations.json")
    rc = cli.main(["run", "--port", str(port), "--hud", "none", "--seconds", "0.2", "--dry-run"])
    assert rc == 0


def test_demo_runs_headless(workdir, capsys):
    rc = cli.main(["demo", "--hud", "none", "--seconds", "0.3"])
    assert rc == 0
