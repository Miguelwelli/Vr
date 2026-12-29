"""Livro de endereços calibrados (``addresses.json``).

Endereços de memória do GTA SA no PS2 **mudam entre revisões** do jogo
(NTSC v1, v2, PAL, cópias "ripadas" etc.) e ainda podem variar com o estado da
partida (alocação do heap). Por isso nada aqui é chumbado no código: o arquivo
JSON guarda o resultado da calibração feita na sua cópia do jogo.

Formato de cada campo::

    {"address": "0x00201000", "type": "u32"}                 # endereço direto
    {"base": "player_vehicle", "offset": 12, "type": "f32"}  # ponteiro + offset

O campo ``base`` é resolvido como ponteiro: primeiro lemos o u32 guardado em
``base`` e somamos ``offset``.
"""

from __future__ import annotations

import json
from dataclasses import dataclass, field
from pathlib import Path
from typing import Any, Dict, Iterable, List, Optional

from .memory import Mem, Number, TYPE_FORMAT, type_width

DEFAULT_PATH = Path("addresses.json")

#: campos que o mod precisa para funcionar (os demais são opcionais)
REQUIRED_FIELDS = ("player_vehicle", "vehicle_speed", "vehicle_health", "vehicle_pos")

#: descrição amigável de cada campo (usada no CLI)
FIELD_HELP: Dict[str, str] = {
    "player_vehicle": "ponteiro para o veículo que o CJ está dirigindo (0 = a pé)",
    "vehicle_speed": "velocidade atual do veículo (float)",
    "vehicle_health": "vida/integridade do veículo (float, 1000 = inteiro)",
    "vehicle_pos": "posição X do veículo (float) — usada para achar os postos",
    "vehicle_pos_y": "posição Y do veículo (float, opcional mas recomendado)",
    "vehicle_pos_z": "posição Z do veículo (float, opcional)",
    "player_money": "dinheiro do CJ (i32) — para cobrar combustível e reparo",
    "engine_on": "estado do motor (u8, opcional) — usado no efeito de pane seca",
}


class AddressError(RuntimeError):
    """Problema na configuração/leitura dos endereços."""


@dataclass
class FieldSpec:
    name: str
    type: str = "u32"
    address: Optional[int] = None
    base: Optional[str] = None
    offset: int = 0
    note: str = ""

    def to_json(self) -> Dict[str, Any]:
        data: Dict[str, Any] = {"type": self.type}
        if self.base:
            data["base"] = self.base
            data["offset"] = self.offset
        elif self.address is not None:
            data["address"] = f"0x{self.address:08X}"
        if self.note:
            data["note"] = self.note
        return data

    @classmethod
    def from_json(cls, name: str, data: Any) -> "FieldSpec":
        if data is None:
            raise AddressError(f"campo '{name}' vazio em addresses.json")
        if isinstance(data, int):
            return cls(name=name, address=data)
        if not isinstance(data, dict):
            raise AddressError(f"campo '{name}' inválido: esperava objeto ou inteiro")
        kind = data.get("type", "u32")
        if kind not in TYPE_FORMAT:
            raise AddressError(f"campo '{name}': tipo '{kind}' desconhecido")
        address = data.get("address")
        if isinstance(address, str):
            address = int(address, 0)
        base = data.get("base")
        offset = int(data.get("offset", 0))
        if address is None and not base:
            raise AddressError(f"campo '{name}': precisa de 'address' ou 'base'")
        return cls(
            name=name,
            type=kind,
            address=address,
            base=base,
            offset=offset,
            note=data.get("note", ""),
        )

    @property
    def width(self) -> int:
        return type_width(self.type)


@dataclass
class AddressBook:
    """Coleção de campos calibrados, salva em JSON."""

    fields: Dict[str, FieldSpec] = field(default_factory=dict)
    game: str = ""
    path: Optional[Path] = None

    # -- persistência -------------------------------------------------------
    @classmethod
    def load(cls, path: Optional[Path] = DEFAULT_PATH) -> "AddressBook":
        path = Path(path) if path else None
        if path is None or not path.exists():
            return cls(path=path)
        data = json.loads(path.read_text(encoding="utf-8"))
        fields = {
            name: FieldSpec.from_json(name, spec)
            for name, spec in (data.get("fields") or {}).items()
        }
        return cls(fields=fields, game=data.get("game", ""), path=path)

    def save(self, path: Optional[Path] = None) -> Path:
        target = Path(path) if path else self.path
        if target is None:
            raise AddressError("nenhum caminho definido para salvar addresses.json")
        target.parent.mkdir(parents=True, exist_ok=True)
        payload = {
            "version": 1,
            "game": self.game,
            "fields": {name: spec.to_json() for name, spec in sorted(self.fields.items())},
        }
        target.write_text(json.dumps(payload, indent=2) + "\n", encoding="utf-8")
        self.path = target
        return target

    # -- edição -------------------------------------------------------------
    def set_address(self, name: str, address: int, kind: str = "u32", note: str = "") -> FieldSpec:
        spec = FieldSpec(name=name, type=kind, address=int(address), note=note)
        self.fields[name] = spec
        return spec

    def set_offset(self, name: str, base: str, offset: int, kind: str = "f32", note: str = "") -> FieldSpec:
        spec = FieldSpec(name=name, type=kind, base=base, offset=int(offset), note=note)
        self.fields[name] = spec
        return spec

    def has(self, name: str) -> bool:
        return name in self.fields

    def missing(self, required: Iterable[str] = REQUIRED_FIELDS) -> List[str]:
        return [name for name in required if name not in self.fields]

    # -- leitura ------------------------------------------------------------
    def resolve(self, name: str, mem: Mem, _depth: int = 0) -> int:
        try:
            spec = self.fields[name]
        except KeyError as exc:
            raise AddressError(f"campo '{name}' não calibrado") from exc
        if _depth > 4:
            raise AddressError(f"cadeia de ponteiros circular em '{name}'")
        if spec.base:
            base_spec = self.fields.get(spec.base)
            if base_spec is None:
                raise AddressError(f"'{name}': campo base '{spec.base}' não existe")
            base_address = self.resolve(spec.base, mem, _depth + 1)
            pointer = int(mem.read(base_address, base_spec.type))
            if not pointer:
                raise AddressError(f"'{name}': o ponteiro base '{spec.base}' está zerado")
            if not mem.valid_pointer(pointer):
                raise AddressError(
                    f"'{name}': '{spec.base}' aponta para 0x{pointer:08X}, fora da RAM do EE"
                )
            return pointer + spec.offset
        if spec.address is None:
            raise AddressError(f"'{name}': sem endereço")
        return spec.address

    def read(self, name: str, mem: Mem) -> Optional[Number]:
        spec = self.fields.get(name)
        if spec is None:
            return None
        try:
            address = self.resolve(name, mem)
        except AddressError:
            return None
        return mem.read(address, spec.type)

    def read_or(self, name: str, mem: Mem, default: float = 0.0) -> float:
        value = self.read(name, mem)
        return float(default if value is None else value)

    def write(self, name: str, mem: Mem, value: Number) -> None:
        spec = self.fields.get(name)
        if spec is None:
            raise AddressError(f"campo '{name}' não calibrado")
        address = self.resolve(name, mem)
        mem.write(address, value, spec.type)

    # -- apresentação -------------------------------------------------------
    def describe(self) -> str:
        if not self.fields:
            return "nenhum campo calibrado ainda"
        lines = []
        for name, spec in sorted(self.fields.items()):
            if spec.base:
                where = f"{spec.base}+0x{spec.offset:X}"
            else:
                where = f"0x{(spec.address or 0):08X}"
            lines.append(f"  {name:16s} {where:22s} {spec.type:4s} {spec.note}")
        missing = self.missing()
        if missing:
            lines.append(f"  faltando: {', '.join(missing)}")
        return "\n".join(lines)


def book_with(fields: Dict[str, tuple]) -> AddressBook:
    """Atalho para construir um livro em testes/demo.

    ``book_with({"vehicle_speed": (0x00202004, "f32")})``
    """
    book = AddressBook()
    for name, spec in fields.items():
        book.set_address(name, int(spec[0]), str(spec[1]))
    return book
