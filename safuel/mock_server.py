"""Emulador de mentira: servidor PINE + "jogo" sintético.

Serve para três coisas:

1. testar o protocolo (``tests/test_pine_protocol.py``) sem PCSX2;
2. testar o scanner e a calibração com um alvo conhecido;
3. **demo** — ``safuel demo`` mostra o mod rodando (inclusive o HUD) sem
   precisar da ISO nem do emulador.

A "memória" é um ``bytearray`` de 32 MB com o mesmo mapa de endereços do EE
(0x00100000 em diante) e um layout fixo que imita o que o mod espera encontrar
no jogo de verdade: uma célula com o ponteiro do veículo, a vida, a velocidade,
a posição e o dinheiro do CJ.
"""

from __future__ import annotations

import math
import socket
import struct
import threading
import time
from dataclasses import dataclass
from typing import Optional, Tuple

from .addresses import AddressBook
from .pine import (
    CMD_GAMEVERSION,
    CMD_ID,
    CMD_LOADSTATE,
    CMD_READ8,
    CMD_READ16,
    CMD_READ32,
    CMD_READ64,
    CMD_SAVESTATE,
    CMD_STATUS,
    CMD_TITLE,
    CMD_UUID,
    CMD_VERSION,
    CMD_WRITE8,
    CMD_WRITE16,
    CMD_WRITE32,
    CMD_WRITE64,
    EMU_RUNNING,
    EMU_SHUTDOWN,
    MAX_REPLY_SIZE,
    MAX_REQUEST_SIZE,
    STATUS_FAIL,
    STATUS_OK,
)
from .stations import KIND_BOTH, Station, StationBook

BASE = 0x00100000
SIZE = 0x02000000 - BASE  # 32 MiB

#: layout do "jogo" falso
PTR_CELL = 0x00200000  # u32 -> STRUCT
MONEY_CELL = 0x00201000  # i32
STRUCT = 0x00210000  # "CVehicle"
OFF_HEALTH = 0x00  # f32
OFF_SPEED = 0x04  # f32
OFF_POS = 0x08  # f32 x3
OFF_MODEL = 0x14  # u16
OFF_ENGINE = 0x18  # u8

STATION_POS = (0.0, 0.0)


@dataclass
class Waypoint:
    x: float
    y: float
    pause: float = 0.0  # segundos parado ao chegar


class MockGame:
    """Estado do jogo sintético (thread-safe o suficiente para a demo)."""

    def __init__(self, start_money: int = 5000, health: float = 1000.0, liters_hint: float = 0.0) -> None:
        self.ram = bytearray(SIZE)
        self.lock = threading.RLock()
        self.running = True
        self.vm_running = True
        self.speed_kmh = 0.0
        self.health = float(health)
        self.x = 0.0
        self.y = 0.0
        self.z = 13.0
        self.money = int(start_money)
        self.model = 405  # Sentinel -> perfil "sedan"
        self.engine_on = 1
        self._waypoints = [
            Waypoint(0.0, 0.0, pause=6.0),  # posto (pausa curta para abastecer)
            Waypoint(180.0, 0.0),
            Waypoint(260.0, 120.0),
            Waypoint(120.0, 220.0),
            Waypoint(-60.0, 140.0),
        ]
        self._target = 1  # já sai andando; o posto é o waypoint 0
        self._paused = 0.0
        self._step_seconds = 0.05
        self._thread: Optional[threading.Thread] = None
        self._write_layout()

    # -- memória ------------------------------------------------------------
    def _write_layout(self) -> None:
        with self.lock:
            self._set(PTR_CELL, "u32", STRUCT)
            self._set(MONEY_CELL, "i32", self.money)
            self._set(STRUCT + OFF_MODEL, "u16", self.model)
            self._sync_vehicle()

    def _offset(self, address: int) -> int:
        return address - BASE

    def _set(self, address: int, kind: str, value) -> None:
        fmt = {"u8": "<B", "i32": "<i", "u32": "<I", "u16": "<H", "f32": "<f"}[kind]
        raw = struct.pack(fmt, value)
        off = self._offset(address)
        if 0 <= off <= SIZE - len(raw):
            self.ram[off : off + len(raw)] = raw

    def _get(self, address: int, kind: str):
        fmt = {"u8": "<B", "i32": "<i", "u32": "<I", "u16": "<H", "f32": "<f"}[kind]
        width = struct.calcsize(fmt)
        off = self._offset(address)
        if not (0 <= off <= SIZE - width):
            return 0
        return struct.unpack(fmt, bytes(self.ram[off : off + width]))[0]

    def _sync_vehicle(self) -> None:
        self._set(STRUCT + OFF_HEALTH, "f32", float(self.health))
        self._set(STRUCT + OFF_SPEED, "f32", float(self.speed_kmh))
        self._set(STRUCT + OFF_POS, "f32", float(self.x))
        self._set(STRUCT + OFF_POS + 4, "f32", float(self.y))
        self._set(STRUCT + OFF_POS + 8, "f32", float(self.z))
        self._set(STRUCT + OFF_ENGINE, "u8", int(self.engine_on))
        self._set(MONEY_CELL, "i32", int(self.money))

    # -- simulação ----------------------------------------------------------
    def tick(self) -> None:
        """Um passo de simulação (chamado ~20x por segundo)."""
        with self.lock:
            if not self.vm_running:
                return
            if self._paused > 0:
                self._paused = max(0.0, self._paused - self._step_seconds)
                self.speed_kmh = max(0.0, self.speed_kmh - 30 * self._step_seconds)
            else:
                target = self._waypoints[self._target]
                dx, dy = target.x - self.x, target.y - self.y
                distance = math.hypot(dx, dy)
                cruise = 55.0  # km/h
                self.speed_kmh = cruise if distance > 1.0 else 0.0
                if distance <= 1.0:
                    if target.pause:
                        self._paused = target.pause
                    self._target = (self._target + 1) % len(self._waypoints)
                else:
                    step = (cruise / 3.6) * self._step_seconds
                    step = min(step, distance)
                    self.x += dx / distance * step
                    self.y += dy / distance * step
            # dano de uso: o carro vai se desgastando
            if self.speed_kmh > 1.0:
                self.health = max(120.0, self.health - 1.2 * self._step_seconds)
            # motor: respeita o que o mod escreveu (pane seca)
            self.speed_kmh = float(self._get(STRUCT + OFF_SPEED, "f32") or self.speed_kmh)
            self.health = float(self._get(STRUCT + OFF_HEALTH, "f32") or self.health)
            self.money = int(self._get(MONEY_CELL, "i32"))
            self._sync_vehicle()

    def start(self, hz: float = 20.0) -> None:
        def loop() -> None:
            interval = 1.0 / hz
            while self.running:
                self.tick()
                time.sleep(interval)

        self._thread = threading.Thread(target=loop, daemon=True, name="mock-game")
        self._thread.start()

    def stop(self) -> None:
        self.running = False
        if self._thread:
            self._thread.join(timeout=1.0)
            self._thread = None

    # -- endereços prontos para o mod --------------------------------------
    def address_book(self) -> AddressBook:
        book = AddressBook(game="MOCK-00000")
        book.set_address("player_vehicle", PTR_CELL, "u32", "ponteiro do veículo")
        book.set_offset("vehicle_health", "player_vehicle", OFF_HEALTH, "f32")
        book.set_offset("vehicle_speed", "player_vehicle", OFF_SPEED, "f32")
        book.set_offset("vehicle_pos", "player_vehicle", OFF_POS, "f32")
        book.set_offset("vehicle_pos_y", "player_vehicle", OFF_POS + 4, "f32")
        book.set_offset("vehicle_pos_z", "player_vehicle", OFF_POS + 8, "f32")
        book.set_offset("vehicle_model", "player_vehicle", OFF_MODEL, "u16")
        book.set_offset("engine_on", "player_vehicle", OFF_ENGINE, "u8")
        book.set_address("player_money", MONEY_CELL, "i32", "dinheiro do CJ")
        return book

    def station_book(self) -> StationBook:
        book = StationBook()
        book.add(Station("Posto Demo", STATION_POS[0], STATION_POS[1], radius=18.0, kind=KIND_BOTH))
        return book


class MockPineServer:
    """Servidor PINE mínimo, compatível com o cliente real."""

    def __init__(
        self,
        game: MockGame,
        host: str = "127.0.0.1",
        port: int = 0,
        title: str = "Grand Theft Auto: San Andreas",
        game_id: str = "SLUS-209.46",
        version: Tuple[int, int, int] = (2, 4, 0),
    ) -> None:
        self.game = game
        self.host = host
        self.port = port
        self.title = title
        self.game_id = game_id
        self.version = version
        self._sock: Optional[socket.socket] = None
        self._thread: Optional[threading.Thread] = None
        self._stop = threading.Event()

    # -- ciclo --------------------------------------------------------------
    def start(self) -> int:
        sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        sock.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        sock.bind((self.host, self.port))
        sock.listen(4)
        self._sock = sock
        self.port = sock.getsockname()[1]
        self._thread = threading.Thread(target=self._accept_loop, daemon=True, name="mock-pine")
        self._thread.start()
        return self.port

    def stop(self) -> None:
        self._stop.set()
        if self._sock is not None:
            try:
                self._sock.close()
            except OSError:
                pass
            self._sock = None
        if self._thread:
            self._thread.join(timeout=1.0)
            self._thread = None

    def __enter__(self) -> "MockPineServer":
        self.start()
        return self

    def __exit__(self, *exc) -> None:
        self.stop()

    # -- loop ---------------------------------------------------------------
    def _accept_loop(self) -> None:
        assert self._sock is not None
        while not self._stop.is_set():
            try:
                conn, _ = self._sock.accept()
            except OSError:
                return
            with conn:
                self._client_loop(conn)

    def _recv_exact(self, conn: socket.socket, size: int) -> Optional[bytes]:
        chunks = []
        remaining = size
        while remaining:
            try:
                chunk = conn.recv(remaining)
            except OSError:
                return None
            if not chunk:
                return None
            chunks.append(chunk)
            remaining -= len(chunk)
        return b"".join(chunks)

    def _client_loop(self, conn: socket.socket) -> None:
        conn.settimeout(5.0)
        while not self._stop.is_set():
            header = self._recv_exact(conn, 4)
            if header is None:
                return
            (total,) = struct.unpack("<I", header)
            if total < 4 or total > MAX_REQUEST_SIZE:
                return
            payload = self._recv_exact(conn, total - 4)
            if payload is None:
                return
            reply = self.parse(payload)
            try:
                conn.sendall(reply)
            except OSError:
                return

    # -- interpretação ------------------------------------------------------
    def parse(self, payload: bytes) -> bytes:
        """Reproduz o laço do ``ParseCommand`` do PCSX2."""
        index = 0
        values = bytearray()
        status = STATUS_OK
        while index < len(payload):
            command = payload[index]
            index += 1
            if command in (CMD_READ8, CMD_READ16, CMD_READ32, CMD_READ64):
                if index + 4 > len(payload):
                    status = STATUS_FAIL
                    break
                (address,) = struct.unpack("<I", payload[index : index + 4])
                index += 4
                width = {CMD_READ8: 1, CMD_READ16: 2, CMD_READ32: 4, CMD_READ64: 8}[command]
                if not self.game.vm_running:
                    status = STATUS_FAIL
                    break
                with self.game.lock:
                    off = address - BASE
                    if 0 <= off <= SIZE - width:
                        raw = bytes(self.game.ram[off : off + width])
                    else:
                        raw = b"\x00" * width
                values += raw
            elif command in (CMD_WRITE8, CMD_WRITE16, CMD_WRITE32, CMD_WRITE64):
                width = {CMD_WRITE8: 1, CMD_WRITE16: 2, CMD_WRITE32: 4, CMD_WRITE64: 8}[command]
                if index + 4 + width > len(payload):
                    status = STATUS_FAIL
                    break
                (address,) = struct.unpack("<I", payload[index : index + 4])
                index += 4
                raw = payload[index : index + width]
                index += width
                if not self.game.vm_running:
                    status = STATUS_FAIL
                    break
                with self.game.lock:
                    off = address - BASE
                    if 0 <= off <= SIZE - width:
                        self.game.ram[off : off + width] = raw
            elif command == CMD_VERSION:
                values += struct.pack("<III", *self.version)
            elif command == CMD_TITLE:
                values += self.title.encode("utf-8") + b"\x00"
            elif command == CMD_ID:
                values += self.game_id.encode("utf-8") + b"\x00"
            elif command == CMD_UUID:
                values += struct.pack("<I", 0xA5A5A5A5)
            elif command == CMD_GAMEVERSION:
                values += struct.pack("<I", 1)
            elif command == CMD_STATUS:
                values += struct.pack("<I", EMU_RUNNING if self.game.vm_running else EMU_SHUTDOWN)
            elif command in (CMD_SAVESTATE, CMD_LOADSTATE):
                index += 1  # consome o slot
            else:
                status = STATUS_FAIL
                break
        if status != STATUS_OK:
            return struct.pack("<IB", 5, STATUS_FAIL)
        total = 5 + len(values)
        if total > MAX_REPLY_SIZE:
            return struct.pack("<IB", 5, STATUS_FAIL)
        return struct.pack("<IB", total, STATUS_OK) + bytes(values)
