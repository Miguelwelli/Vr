"""Cliente do protocolo PINE (PCSX2 IPC).

Formato binário (tudo little-endian), conforme ``pcsx2/PINE.cpp``:

    requisição:  u32 tamanho_total | comando(u8) endereço(u32) [argumento...] ...
    resposta:    u32 tamanho_total | status(u8) valores...

``tamanho_total`` inclui os próprios 4 bytes do campo de tamanho, então o
número de bytes que ainda virão é ``tamanho_total - 4``.

Um único pacote pode carregar **vários comandos** (o servidor roda um laço
sobre o buffer). Isso é o que permite ler blocos grandes de memória de forma
rápida: em vez de um round-trip por valor, empacotamos centenas de leituras
por mensagem (ver :meth:`PineClient.read_block`).

Endereço do servidor:
    * Windows  -> TCP 127.0.0.1:28011 (slot = porta)
    * Linux/macOS -> socket unix ``$XDG_RUNTIME_DIR/pcsx2.sock`` (ou /tmp),
      com sufixo ``.<slot>`` quando o slot não é o padrão.
"""

from __future__ import annotations

import os
import socket
import struct
import sys
import time
from dataclasses import dataclass
from typing import List, Optional, Sequence, Tuple

DEFAULT_SLOT = 28011
DEFAULT_HOST = "127.0.0.1"

# --- comandos (enum IPCCommand do PCSX2) -----------------------------------
CMD_READ8 = 0x00
CMD_READ16 = 0x01
CMD_READ32 = 0x02
CMD_READ64 = 0x03
CMD_WRITE8 = 0x04
CMD_WRITE16 = 0x05
CMD_WRITE32 = 0x06
CMD_WRITE64 = 0x07
CMD_VERSION = 0x08
CMD_SAVESTATE = 0x09
CMD_LOADSTATE = 0x0A
CMD_TITLE = 0x0B
CMD_ID = 0x0C
CMD_UUID = 0x0D
CMD_GAMEVERSION = 0x0E
CMD_STATUS = 0x0F

STATUS_OK = 0x00
STATUS_FAIL = 0xFF

#: status do emulador (enum EmuStatus)
EMU_RUNNING = 0
EMU_PAUSED = 1
EMU_SHUTDOWN = 2

#: limites do servidor PCSX2 (MAX_IPC_SIZE / MAX_IPC_RETURN_SIZE)
MAX_REQUEST_SIZE = 650000
MAX_REPLY_SIZE = 450000

READ_CMD = {1: CMD_READ8, 2: CMD_READ16, 4: CMD_READ32, 8: CMD_READ64}
WRITE_CMD = {1: CMD_WRITE8, 2: CMD_WRITE16, 4: CMD_WRITE32, 8: CMD_WRITE64}


class PineError(RuntimeError):
    """Erro genérico de comunicação com o PINE."""


class PineNotConnected(PineError):
    """Não foi possível falar com o emulador."""


class PineGameNotRunning(PineError):
    """Conectou, mas o jogo não está em execução (VM inválida)."""


def default_socket_path(slot: int = DEFAULT_SLOT) -> Optional[str]:
    """Caminho do socket unix usado em Linux/macOS (``None`` no Windows)."""
    if os.name == "nt":
        return None
    if sys.platform == "darwin":
        base = os.environ.get("TMPDIR")
    else:
        base = os.environ.get("XDG_RUNTIME_DIR")
    base = base or "/tmp"
    path = os.path.join(base.rstrip("/"), "pcsx2.sock")
    if slot != DEFAULT_SLOT:
        path += f".{slot}"
    return path


@dataclass
class EmulatorInfo:
    """Informações devolvidas pelo emulador."""

    version: Tuple[int, ...]
    title: str = ""
    game_id: str = ""
    status: int = EMU_RUNNING

    @property
    def status_name(self) -> str:
        return {EMU_RUNNING: "rodando", EMU_PAUSED: "pausado", EMU_SHUTDOWN: "desligado"}.get(
            self.status, f"desconhecido({self.status})"
        )


class PineClient:
    """Conexão PINE de baixo nível.

    O uso normal é::

        with PineClient() as pine:
            print(pine.read32(0x00100000))
    """

    def __init__(
        self,
        host: str = DEFAULT_HOST,
        port: int = DEFAULT_SLOT,
        socket_path: Optional[str] = None,
        timeout: float = 3.0,
        auto_socket: bool = True,
    ) -> None:
        self.host = host
        self.port = port
        self.timeout = timeout
        if socket_path is None and auto_socket:
            socket_path = default_socket_path(port)
        self.socket_path = socket_path
        self._sock: Optional[socket.socket] = None
        self._batches = 0

    @classmethod
    def tcp(cls, host: str = DEFAULT_HOST, port: int = DEFAULT_SLOT, **kwargs) -> "PineClient":
        """Força conexão TCP (usado pelos testes e pelo servidor de demo)."""
        return cls(host=host, port=port, socket_path=None, auto_socket=False, **kwargs)

    # -- ciclo de vida ------------------------------------------------------
    def __enter__(self) -> "PineClient":
        self.connect()
        return self

    def __exit__(self, *exc) -> None:
        self.close()

    def connect(self) -> "PineClient":
        if self._sock is not None:
            return self
        if self.socket_path:
            sock = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
            target = self.socket_path
        else:
            sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
            target = (self.host, self.port)
        sock.settimeout(self.timeout)
        try:
            sock.connect(target)
        except OSError as exc:  # socket inexistente/recusado
            sock.close()
            raise PineNotConnected(self._describe_failure(target, exc)) from exc
        try:
            sock.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
        except OSError:
            pass
        self._sock = sock
        return self

    def _describe_failure(self, target, exc: OSError) -> str:
        if self.socket_path:
            return (
                f"não consegui conectar no socket PINE ({self.socket_path}): {exc}. "
                "Verifique se o PCSX2 está aberto e se 'Enable PINE Server' está ligado "
                "(Configurações > Avançado)."
            )
        host, port = target
        return (
            f"não consegui conectar em {host}:{port} ({exc}). "
            "Abra o PCSX2 e ligue Configurações > Avançado > 'Enable PINE Server'."
        )

    def close(self) -> None:
        if self._sock is not None:
            try:
                self._sock.close()
            finally:
                self._sock = None

    @property
    def connected(self) -> bool:
        return self._sock is not None

    # -- transporte ---------------------------------------------------------
    def _recv_exact(self, size: int) -> bytes:
        assert self._sock is not None
        chunks = []
        remaining = size
        while remaining > 0:
            try:
                chunk = self._sock.recv(remaining)
            except socket.timeout as exc:
                raise PineError("timeout esperando resposta do PINE") from exc
            if not chunk:
                raise PineError("o emulador fechou a conexão PINE")
            chunks.append(chunk)
            remaining -= len(chunk)
        return b"".join(chunks)

    def _transact(self, payload: bytes) -> bytes:
        """Envia comandos e devolve o payload útil da resposta (sem o status)."""
        if self._sock is None:
            self.connect()
        assert self._sock is not None
        if not payload:
            raise ValueError("payload vazio")
        total = len(payload) + 4
        if total > MAX_REQUEST_SIZE:
            raise PineError(f"mensagem PINE grande demais ({total} bytes)")
        self._sock.sendall(struct.pack("<I", total) + payload)

        header = self._recv_exact(4)
        (reply_size,) = struct.unpack("<I", header)
        if reply_size < 4:
            raise PineError(f"resposta PINE inválida (tamanho {reply_size})")
        body = self._recv_exact(reply_size - 4)
        status = body[0]
        self._batches += 1
        if status != STATUS_OK:
            raise PineGameNotRunning(
                "o PINE respondeu falha (0xFF): normalmente significa que o jogo "
                "não está rodando/não está com a VM ativa."
            )
        return body[1:]

    @property
    def batch_count(self) -> int:
        """Quantas mensagens foram trocadas (útil para medir performance)."""
        return self._batches

    # -- comandos simples ---------------------------------------------------
    def _read(self, address: int, width: int) -> int:
        cmd = READ_CMD[width]
        data = self._transact(struct.pack("<BI", cmd, address))
        return int.from_bytes(data, "little")

    def _write(self, address: int, value: int, width: int) -> None:
        cmd = WRITE_CMD[width]
        payload = struct.pack("<BI", cmd, address) + int(value).to_bytes(width, "little")
        self._transact(payload)

    def read8(self, address: int) -> int:
        return self._read(address, 1)

    def read16(self, address: int) -> int:
        return self._read(address, 2)

    def read32(self, address: int) -> int:
        return self._read(address, 4)

    def read64(self, address: int) -> int:
        return self._read(address, 8)

    def write8(self, address: int, value: int) -> None:
        self._write(address, value, 1)

    def write16(self, address: int, value: int) -> None:
        self._write(address, value, 2)

    def write32(self, address: int, value: int) -> None:
        self._write(address, value, 4)

    def write64(self, address: int, value: int) -> None:
        self._write(address, value, 8)

    # -- leitura em lote ----------------------------------------------------
    def read_many(self, addresses: Sequence[int], width: int = 4, per_message: int = 4096) -> List[int]:
        """Lê vários endereços arbitrários agrupando comandos por mensagem."""
        if width not in READ_CMD:
            raise ValueError("largura deve ser 1, 2, 4 ou 8")
        max_per_msg = min(
            per_message,
            (MAX_REQUEST_SIZE - 4) // 5,
            (MAX_REPLY_SIZE - 5) // width,
        )
        cmd = READ_CMD[width]
        out: List[int] = []
        for start in range(0, len(addresses), max_per_msg):
            chunk = addresses[start : start + max_per_msg]
            payload = b"".join(struct.pack("<BI", cmd, int(a)) for a in chunk)
            data = self._transact(payload)
            expected = width * len(chunk)
            if len(data) != expected:
                raise PineError(
                    f"resposta inesperada: esperava {expected} bytes, recebi {len(data)}"
                )
            out.extend(int.from_bytes(data[i : i + width], "little") for i in range(0, expected, width))
        return out

    def read_block(self, address: int, size: int, words_per_message: int = 8192) -> bytes:
        """Lê ``size`` bytes contíguos de forma vetorizada (comandos empacotados)."""
        if size <= 0:
            return b""
        step = words_per_message * 8
        out = bytearray()
        offset = 0
        while offset < size:
            remaining = size - offset
            current = min(step, remaining)
            addr = address + offset
            body = bytearray()
            full64 = current // 8
            if full64:
                body += b"".join(
                    struct.pack("<BI", CMD_READ64, addr + i * 8) for i in range(full64)
                )
            tail = current - full64 * 8
            tail_addr = addr + full64 * 8
            if tail >= 4:
                body += struct.pack("<BI", CMD_READ32, tail_addr)
                tail_addr += 4
                tail -= 4
            if tail >= 2:
                body += struct.pack("<BI", CMD_READ16, tail_addr)
                tail_addr += 2
                tail -= 2
            if tail >= 1:
                body += struct.pack("<BI", CMD_READ8, tail_addr)
            data = self._transact(bytes(body))
            out += data
            offset += current
        return bytes(out)

    # -- metadados ----------------------------------------------------------
    def _string_command(self, cmd: int) -> str:
        data = self._transact(struct.pack("<B", cmd))
        return data.rstrip(b"\x00").decode("utf-8", "replace")

    def version(self) -> Tuple[int, ...]:
        data = self._transact(struct.pack("<B", CMD_VERSION))
        count = len(data) // 4
        if count == 0:
            return ()
        return struct.unpack("<" + "I" * count, data[: count * 4])

    def title(self) -> str:
        return self._string_command(CMD_TITLE)

    def game_id(self) -> str:
        return self._string_command(CMD_ID)

    def status(self) -> int:
        data = self._transact(struct.pack("<B", CMD_STATUS))
        return int.from_bytes(data[:4], "little") if data else -1

    def info(self) -> EmulatorInfo:
        info = EmulatorInfo(version=self.version())
        try:
            info.title = self.title()
            info.game_id = self.game_id()
            info.status = self.status()
        except PineGameNotRunning:
            info.status = EMU_SHUTDOWN
        except PineError:
            pass
        return info

    def savestate(self, slot: int = 0) -> None:
        self._transact(struct.pack("<BB", CMD_SAVESTATE, slot & 0xFF))

    def loadstate(self, slot: int = 0) -> None:
        self._transact(struct.pack("<BB", CMD_LOADSTATE, slot & 0xFF))


def wait_for_pine(
    client: Optional[PineClient] = None,
    timeout: float = 5.0,
    interval: float = 0.25,
    **kwargs,
) -> PineClient:
    """Tenta conectar repetidamente até ``timeout`` segundos."""
    client = client or PineClient(**kwargs)
    deadline = time.monotonic() + timeout
    last: Optional[Exception] = None
    while time.monotonic() < deadline:
        try:
            client.connect()
            return client
        except PineNotConnected as exc:
            last = exc
            time.sleep(interval)
    raise PineNotConnected(str(last) if last else "timeout conectando ao PINE")
