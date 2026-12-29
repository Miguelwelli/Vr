"""Acesso tipado à memória do PS2 em cima do cliente PINE."""

from __future__ import annotations

import struct
from typing import Dict, List, Sequence, Tuple, Union

from .pine import PineClient

Number = Union[int, float]

#: formato struct de cada tipo suportado pelo livro de endereços
TYPE_FORMAT: Dict[str, str] = {
    "u8": "<B",
    "i8": "<b",
    "u16": "<H",
    "i16": "<h",
    "u32": "<I",
    "i32": "<i",
    "u64": "<Q",
    "i64": "<q",
    "f32": "<f",
    "f64": "<d",
}

TYPE_WIDTH: Dict[str, int] = {name: struct.calcsize(fmt) for name, fmt in TYPE_FORMAT.items()}


def type_width(kind: str) -> int:
    try:
        return TYPE_WIDTH[kind]
    except KeyError as exc:
        raise ValueError(f"tipo desconhecido: {kind}") from exc


class Mem:
    """Fachada tipada: ``mem.read(addr, "f32")`` / ``mem.write(addr, 55.0, "f32")``."""

    def __init__(self, pine: PineClient) -> None:
        self.pine = pine
        if not pine.connected:
            pine.connect()

    # -- leitura/escrita de um valor ---------------------------------------
    def read(self, address: int, kind: str = "u32") -> Number:
        fmt = TYPE_FORMAT[kind]
        width = TYPE_WIDTH[kind]
        raw = self.pine.read_block(address, width, words_per_message=1)
        return struct.unpack(fmt, raw)[0]

    def write(self, address: int, value: Number, kind: str = "u32") -> None:
        fmt = TYPE_FORMAT[kind]
        width = TYPE_WIDTH[kind]
        if kind.startswith("f"):
            raw = struct.pack(fmt, float(value))
        else:
            raw = struct.pack(fmt, int(value))
        # escreve usando o comando do tamanho certo
        if width == 1:
            self.pine.write8(address, raw[0])
        elif width == 2:
            self.pine.write16(address, int.from_bytes(raw, "little"))
        elif width == 4:
            self.pine.write32(address, int.from_bytes(raw, "little"))
        else:
            self.pine.write64(address, int.from_bytes(raw, "little"))

    # -- muitos valores -----------------------------------------------------
    def read_many(self, addresses: Sequence[int], kind: str = "u32") -> List[Number]:
        fmt = TYPE_FORMAT[kind]
        width = TYPE_WIDTH[kind]
        raws = self.pine.read_many(addresses, width=width)
        return [struct.unpack(fmt, r.to_bytes(width, "little"))[0] for r in raws]

    def read_block(self, address: int, size: int) -> bytes:
        return self.pine.read_block(address, size)

    def read_vec3(self, address: int, kind: str = "f32") -> Tuple[float, float, float]:
        width = TYPE_WIDTH[kind]
        raw = self.pine.read_block(address, width * 3, words_per_message=1)
        values = struct.unpack(TYPE_FORMAT[kind] * 3, raw)
        return float(values[0]), float(values[1]), float(values[2])

    # -- utilidades ---------------------------------------------------------
    def valid_pointer(self, address: int, low: int = 0x00100000, high: int = 0x02000000) -> bool:
        """Um ponteiro plausível para a RAM principal do EE."""
        return isinstance(address, int) and low <= address < high

    def snapshot(self, address: int, size: int) -> bytes:
        return self.pine.read_block(address, size)


def format_bytes(raw: bytes) -> str:
    return " ".join(f"{b:02X}" for b in raw)
