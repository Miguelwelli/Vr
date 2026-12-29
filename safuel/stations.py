"""Cadastro de postos e oficinas (``stations.json``).

O mod reconhece o posto por **distância** até o veículo. Isso evita depender de
ícones/blips do jogo (que o mod não consegue criar no PS2) e funciona igual em
qualquer revisão do jogo.

Não embuto coordenadas "de ouvido": cada entrada é cadastrada na sua cópia do
jogo com ``safuel station capture NOME`` (estaciona no posto e roda o comando)
ou manualmente com ``safuel station add``.
"""

from __future__ import annotations

import json
import math
from dataclasses import dataclass, field
from pathlib import Path
from typing import Iterable, List, Optional

DEFAULT_PATH = Path("stations.json")

KIND_FUEL = "fuel"
KIND_SERVICE = "service"
KIND_BOTH = "both"

VALID_KINDS = (KIND_FUEL, KIND_SERVICE, KIND_BOTH)


@dataclass
class Station:
    name: str
    x: float
    y: float
    z: float = 0.0
    radius: float = 14.0
    kind: str = KIND_BOTH
    enabled: bool = True
    note: str = ""

    def distance_to(self, x: float, y: float) -> float:
        return math.hypot(self.x - float(x), self.y - float(y))

    def distance_3d(self, x: float, y: float, z: float) -> float:
        return math.sqrt((self.x - x) ** 2 + (self.y - y) ** 2 + (self.z - z) ** 2)

    def in_range(self, x: float, y: float, radius: Optional[float] = None) -> bool:
        limit = self.radius if radius is None else radius
        return self.distance_to(x, y) <= max(0.0, limit)

    @property
    def sells_fuel(self) -> bool:
        return self.kind in (KIND_FUEL, KIND_BOTH)

    @property
    def repairs(self) -> bool:
        return self.kind in (KIND_SERVICE, KIND_BOTH)

    def to_json(self) -> dict:
        return {
            "name": self.name,
            "x": round(self.x, 3),
            "y": round(self.y, 3),
            "z": round(self.z, 3),
            "radius": self.radius,
            "kind": self.kind,
            "enabled": self.enabled,
            **({"note": self.note} if self.note else {}),
        }

    @classmethod
    def from_json(cls, data: dict) -> "Station":
        kind = str(data.get("kind", KIND_BOTH)).lower()
        if kind not in VALID_KINDS:
            raise ValueError(f"tipo de posto inválido: {kind}")
        return cls(
            name=str(data["name"]),
            x=float(data["x"]),
            y=float(data["y"]),
            z=float(data.get("z", 0.0)),
            radius=float(data.get("radius", 14.0)),
            kind=kind,
            enabled=bool(data.get("enabled", True)),
            note=str(data.get("note", "")),
        )

    def __str__(self) -> str:
        tags = []
        if self.sells_fuel:
            tags.append("combustível")
        if self.repairs:
            tags.append("oficina")
        status = "" if self.enabled else " (desativado)"
        return (
            f"{self.name} [{', '.join(tags)}] "
            f"({self.x:.1f}, {self.y:.1f}) raio {self.radius:.0f}m{status}"
        )


@dataclass
class StationBook:
    stations: List[Station] = field(default_factory=list)
    path: Optional[Path] = None

    # -- persistência -------------------------------------------------------
    @classmethod
    def load(cls, path: Optional[Path] = DEFAULT_PATH) -> "StationBook":
        path = Path(path) if path else None
        if path is None or not path.exists():
            return cls(path=path)
        raw = json.loads(path.read_text(encoding="utf-8"))
        items = raw.get("stations", raw if isinstance(raw, list) else [])
        return cls(stations=[Station.from_json(item) for item in items], path=path)

    def save(self, path: Optional[Path] = None) -> Path:
        target = Path(path) if path else self.path or DEFAULT_PATH
        target.parent.mkdir(parents=True, exist_ok=True)
        payload = {"version": 1, "stations": [s.to_json() for s in self.stations]}
        target.write_text(json.dumps(payload, indent=2) + "\n", encoding="utf-8")
        self.path = target
        return target

    # -- consulta -----------------------------------------------------------
    def active(self) -> Iterable[Station]:
        return (s for s in self.stations if s.enabled)

    def add(self, station: Station, replace: bool = False) -> Station:
        existing = self.find(station.name)
        if existing is not None and not replace:
            raise ValueError(f"já existe um posto chamado '{station.name}' (use --replace)")
        if existing is not None:
            self.stations[self.stations.index(existing)] = station
            return station
        self.stations.append(station)
        return station

    def remove(self, name: str) -> bool:
        found = self.find(name)
        if found is None:
            return False
        self.stations.remove(found)
        return True

    def find(self, name: str) -> Optional[Station]:
        lowered = name.strip().lower()
        for station in self.stations:
            if station.name.lower() == lowered:
                return station
        return None

    def in_range(self, x: float, y: float) -> Optional[Station]:
        best: Optional[Station] = None
        best_distance = float("inf")
        for station in self.active():
            distance = station.distance_to(x, y)
            if distance <= station.radius and distance < best_distance:
                best, best_distance = station, distance
        return best

    def nearest(self, x: float, y: float, only_enabled: bool = True) -> Optional[Station]:
        pool = self.active() if only_enabled else self.stations
        best: Optional[Station] = None
        best_distance = float("inf")
        for station in pool:
            distance = station.distance_to(x, y)
            if distance < best_distance:
                best, best_distance = station, distance
        return best

    def __len__(self) -> int:
        return len(self.stations)

    def describe(self) -> str:
        if not self.stations:
            return "nenhum posto cadastrado (use 'safuel station capture NOME')"
        return "\n".join(f"  {s}" for s in self.stations)
