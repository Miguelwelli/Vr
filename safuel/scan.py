"""Scanner de memória estilo "Cheat Engine" para calibrar os endereços.

O PINE não tem busca de memória, mas tem duas coisas que tornam a busca
viável: leitura em lote (vários comandos por mensagem) e leitura de blocos
contíguos. Com isso dá para varrer os 32 MB da RAM do EE em alguns segundos.

Fluxo típico (o mesmo de um cheat table):

    n = Narrower.search(mem, "f32", equal=1000.0)   # 1ª varredura
    n.filter(changed=True)                          # bati o carro
    n.filter(decreased=True)                        # vida caiu
    print(n.candidates, n.values)
"""

from __future__ import annotations

import struct
from dataclasses import dataclass, field
from typing import List, Optional

from .memory import TYPE_FORMAT, TYPE_WIDTH, Mem

EE_RAM_START = 0x00100000
EE_RAM_END = 0x02000000  # 32 MB de RAM principal

#: quantos bytes lemos por vez ao varrer (múltiplo de 8 e de qualquer largura)
BLOCK_SIZE = 64 * 1024


def _as_float(value: float) -> float:
    return float(value)


@dataclass
class Narrower:
    """Conjunto de candidatos que vai sendo reduzido por comparações."""

    mem: Mem
    kind: str
    addresses: List[int] = field(default_factory=list)
    last_values: List[float] = field(default_factory=list)

    # -- criação ------------------------------------------------------------
    @classmethod
    def search(
        cls,
        mem: Mem,
        kind: str = "f32",
        start: int = EE_RAM_START,
        end: int = EE_RAM_END,
        *,
        equal: Optional[float] = None,
        lo: Optional[float] = None,
        hi: Optional[float] = None,
        tol: float = 1e-4,
        max_candidates: int = 500_000,
    ) -> "Narrower":
        """Varre a região inteira guardando os endereços que casam com o filtro."""
        width = TYPE_WIDTH[kind]
        fmt = TYPE_FORMAT[kind]
        step = BLOCK_SIZE - (BLOCK_SIZE % width)
        addresses: List[int] = []
        values: List[float] = []
        addr = start
        while addr < end and len(addresses) < max_candidates:
            size = min(step, end - addr)
            size -= size % width
            if size <= 0:
                break
            raw = mem.read_block(addr, size)
            # unpack em bloco
            count = size // width
            unpacked = struct.unpack("<" + fmt[1:] * count, raw) if count <= 4096 else None
            if unpacked is None:
                unpacked = [v[0] for v in struct.iter_unpack(fmt, raw)]
            for index, value in enumerate(unpacked):
                keep = True
                if equal is not None:
                    if kind.startswith("f"):
                        keep = abs(float(value) - float(equal)) <= tol
                    else:
                        keep = int(value) == int(equal)
                if keep and lo is not None:
                    keep = value >= lo
                if keep and hi is not None:
                    keep = value <= hi
                if keep:
                    addresses.append(addr + index * width)
                    values.append(float(value))
                    if len(addresses) >= max_candidates:
                        break
            addr += size
        return cls(mem=mem, kind=kind, addresses=addresses, last_values=values)

    # -- estado -------------------------------------------------------------
    def __len__(self) -> int:
        return len(self.addresses)

    def __bool__(self) -> bool:
        return bool(self.addresses)

    def refresh(self) -> List[float]:
        if not self.addresses:
            return []
        self.last_values = [float(v) for v in self.mem.read_many(self.addresses, self.kind)]
        return self.last_values

    # -- filtros ------------------------------------------------------------
    def filter(
        self,
        *,
        kind: Optional[str] = None,
        changed: Optional[bool] = None,
        increased: Optional[bool] = None,
        decreased: Optional[bool] = None,
        equal: Optional[float] = None,
        lo: Optional[float] = None,
        hi: Optional[float] = None,
        tol: float = 1e-4,
    ) -> "Narrower":
        """Compara o estado atual com o último snapshot (ou filtra por valor)."""
        if kind:
            self.kind = kind
        previous = self.last_values
        current = self.refresh()
        if not current:
            return self
        keep_addr: List[int] = []
        keep_val: List[float] = []
        for index, value in enumerate(current):
            before = previous[index] if index < len(previous) else value
            ok = True
            if changed is not None:
                now_changed = abs(value - before) > tol
                ok = ok and (now_changed == changed)
            if ok and increased is not None:
                ok = (value > before + tol) == increased
            if ok and decreased is not None:
                ok = (value < before - tol) == decreased
            if ok and equal is not None:
                if self.kind.startswith("f"):
                    ok = abs(value - float(equal)) <= tol
                else:
                    ok = int(value) == int(equal)
            if ok and lo is not None:
                ok = value >= lo
            if ok and hi is not None:
                ok = value <= hi
            if ok:
                keep_addr.append(self.addresses[index])
                keep_val.append(value)
        self.addresses = keep_addr
        self.last_values = keep_val
        return self

    # -- apresentação -------------------------------------------------------
    def rows(self, limit: Optional[int] = None) -> List[tuple]:
        pairs = list(zip(self.addresses, self.last_values))
        return pairs[:limit] if limit else pairs

    def describe(self, limit: int = 20) -> str:
        lines = [f"{len(self.addresses)} candidato(s) (tipo {self.kind})"]
        for address, value in self.rows(limit):
            lines.append(f"  0x{address:08X}  {_fmt_value(value, self.kind)}")
        if len(self.addresses) > limit:
            lines.append(f"  ... e mais {len(self.addresses) - limit}")
        return "\n".join(lines)


def _fmt_value(value: float, kind: str) -> str:
    if kind.startswith("f"):
        return f"{value:.4f}"
    return str(int(value))


def find_pointer_to(
    mem: Mem,
    target: int,
    start: int = EE_RAM_START,
    end: int = EE_RAM_END,
) -> List[int]:
    """Procura células u32 que apontam para ``target`` (para achar ponteiros)."""
    step = BLOCK_SIZE - (BLOCK_SIZE % 4)
    hits: List[int] = []
    addr = start
    while addr < end:
        size = min(step, end - addr)
        size -= size % 4
        if size <= 0:
            break
        raw = mem.read_block(addr, size)
        values = struct.unpack("<" + "I" * (size // 4), raw)
        for index, value in enumerate(values):
            if value == target:
                hits.append(addr + index * 4)
        addr += size
    return hits
