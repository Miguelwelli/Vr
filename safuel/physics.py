"""Modelo de combustível e manutenção — puro Python, sem memória.

Separar a simulação da leitura de memória tem duas vantagens: dá para testar
tudo (``tests/test_physics.py``) e dá para ajustar o "feeling" do mod sem
tocar em endereço nenhum.

Ideias do modelo:

* O consumo tem um custo fixo (motor ligado, parado) e um custo por km.
* A **aceleração** pesa: pisar fundo consome bem mais do que manter a velocidade.
* Motor desgastado (km desde a última revisão) aumenta o consumo e reduz a
  tolerância a dano.
* Tanque vazio = pane seca: sem torque, o carro só anda na inércia.
"""

from __future__ import annotations

from dataclasses import dataclass
from typing import Dict


# --------------------------------------------------------------------------
# Perfis de veículo
# --------------------------------------------------------------------------
@dataclass(frozen=True)
class VehicleProfile:
    """Como um tipo de veículo bebe e aguenta."""

    kind: str
    label: str
    tank_liters: float
    idle_lph: float  # litros por hora com o motor ligado e o carro parado
    l_per_km: float  # consumo de cruzeiro
    accel_factor: float  # sensibilidade à aceleração (0 = ignora o acelerador)
    max_health: float = 1000.0

    @property
    def idle_lps(self) -> float:
        return self.idle_lph / 3600.0


#: Perfis em **escala San Andreas** (não escala real).
#:
#: A cidade tem ~5x5 km, então um tanque realista (600 km) nunca acabaria.
#: Aqui um sedã cheio (60 L) roda ~25 km de jogo, o que dá ~25-30 minutos de
#: direção normal e faz o posto virar parte do gameplay.
PROFILES: Dict[str, VehicleProfile] = {
    "compact": VehicleProfile("compact", "Compacto", 45, 12.0, 2.0, 0.9),
    "sedan": VehicleProfile("sedan", "Sedã", 60, 14.0, 2.4, 1.0),
    "muscle": VehicleProfile("muscle", "Muscle", 65, 22.0, 3.6, 1.5),
    "sports": VehicleProfile("sports", "Esportivo", 55, 18.0, 3.4, 1.7),
    "suv": VehicleProfile("suv", "SUV / picape", 75, 16.0, 3.0, 1.1),
    "van": VehicleProfile("van", "Van / utilitário", 80, 18.0, 3.2, 1.0),
    "truck": VehicleProfile("truck", "Caminhão", 150, 30.0, 7.0, 1.4),
    "bus": VehicleProfile("bus", "Ônibus", 200, 34.0, 9.0, 1.2),
    "bike": VehicleProfile("bike", "Moto", 16, 6.0, 1.2, 0.7),
    "default": VehicleProfile("default", "Veículo", 55, 15.0, 2.6, 1.0),
}


def profile_for(kind: str) -> VehicleProfile:
    return PROFILES.get(kind, PROFILES["default"])


# --------------------------------------------------------------------------
# Configurações do mod
# --------------------------------------------------------------------------
@dataclass
class FuelSettings:
    """Números que o jogador pode ajustar no ``config.json``."""

    price_per_liter: float = 6.0
    repair_price_per_health: float = 2.0
    service_interval_km: float = 900.0
    low_fuel_warn: float = 0.18  # fração do tanque que dispara o aviso
    reserve_fraction: float = 0.06  # "reserva": abaixo disso o motor falha
    station_speed_limit_kmh: float = 6.0  # precisa estar quase parado para abastecer
    wear_penalty: float = 0.30  # +30% de consumo com o motor "no fim"
    panic_engine_cut: bool = True  # cortar o motor na pane seca
    time_scale: float = 1.0  # >1 = combustível acaba mais rápido


# --------------------------------------------------------------------------
# Estado de um veículo
# --------------------------------------------------------------------------
@dataclass
class StepResult:
    liters_used: float = 0.0
    km_driven: float = 0.0
    load: float = 1.0
    empty: bool = False
    just_emptied: bool = False
    low_fuel: bool = False


@dataclass
class VehicleState:
    """O que o mod guarda por veículo (tanque + desgaste)."""

    key: int
    profile: VehicleProfile
    liters: float = 0.0
    km_since_service: float = 0.0
    total_km: float = 0.0
    stalled: bool = False
    last_speed: float = 0.0
    warned_low: bool = False

    def __post_init__(self) -> None:
        if self.liters <= 0:
            self.liters = self.profile.tank_liters

    # -- derivados ----------------------------------------------------------
    @property
    def capacity(self) -> float:
        return self.profile.tank_liters

    @property
    def fraction(self) -> float:
        return max(0.0, min(1.0, self.liters / self.capacity)) if self.capacity else 0.0

    @property
    def is_empty(self) -> bool:
        return self.liters <= 1e-6

    def wear(self, settings: FuelSettings) -> float:
        """Desgaste normalizado 0..1 desde a última revisão."""
        if settings.service_interval_km <= 0:
            return 0.0
        return max(0.0, min(1.0, self.km_since_service / settings.service_interval_km))

    def consumption_multiplier(self, settings: FuelSettings) -> float:
        return 1.0 + settings.wear_penalty * self.wear(settings)

    # -- simulação ----------------------------------------------------------
    def step(
        self,
        dt: float,
        speed_kmh: float,
        accel_kmh_s: float,
        settings: FuelSettings,
        engine_on: bool = True,
    ) -> StepResult:
        """Avança ``dt`` segundos com o carro a ``speed_kmh``.

        ``accel_kmh_s`` é a derivada da velocidade (km/h por segundo) — é o que
        dá o "peso do pé no acelerador" sem precisar ler o analógico do controle.
        """
        result = StepResult()
        if dt <= 0:
            return result
        speed_kmh = max(0.0, float(speed_kmh))
        accel = float(accel_kmh_s)
        dt = dt * max(0.05, settings.time_scale)

        # 1) carga do motor: 1.0 em cruzeiro, até ~2.5 pisando fundo
        accel_load = 1.0
        if accel > 0.5:
            accel_load += self.profile.accel_factor * min(accel / 12.0, 1.5)
        elif accel < -0.5:
            accel_load *= 0.85  # freio motor: quase não gasta
        result.load = accel_load

        # 2) taxa instantânea (L/s) = parado + velocidade * consumo por km
        rate = self.profile.idle_lps + (speed_kmh * self.profile.l_per_km) / 3600.0
        rate *= accel_load * self.consumption_multiplier(settings)
        if not engine_on:
            rate = 0.0

        used = rate * dt
        if engine_on:
            used = min(used, self.liters)
            self.liters -= used
        result.liters_used = used

        # 3) quilometragem (velocidade do jogo é km/h)
        km = speed_kmh * dt / 3600.0
        self.total_km += km
        self.km_since_service += km
        result.km_driven = km

        # 4) estado do tanque
        was_empty = self.stalled
        if self.liters <= 1e-6:
            self.liters = 0.0
            self.stalled = True
        elif self.fraction > settings.reserve_fraction:
            self.stalled = False
        result.just_emptied = self.stalled and not was_empty
        result.empty = self.stalled
        result.low_fuel = 0.0 < self.fraction <= settings.low_fuel_warn
        if not result.low_fuel:
            self.warned_low = False
        self.last_speed = speed_kmh
        return result

    # -- abastecimento ------------------------------------------------------
    def free_space(self) -> float:
        return max(0.0, self.capacity - self.liters)

    def refuel(self, liters: float) -> float:
        """Enche até ``liters``; devolve quanto entrou de fato."""
        added = max(0.0, min(float(liters), self.free_space()))
        self.liters = min(self.capacity, self.liters + added)
        if self.liters > 1e-6:
            self.stalled = False
        return added

    def service(self) -> None:
        self.km_since_service = 0.0

    def summary(self) -> str:
        return (
            f"{int(round(self.fraction * 100))}% "
            f"({self.liters:.1f}/{self.capacity:.0f} L) "
            f"desde a revisão {self.km_since_service:.0f} km"
        )


# --------------------------------------------------------------------------
# Economia: posto e oficina
# --------------------------------------------------------------------------
@dataclass
class RefuelPlan:
    liters: float = 0.0
    cost: float = 0.0
    affordable: bool = True

    @property
    def empty(self) -> bool:
        return self.liters <= 1e-6


@dataclass
class RepairPlan:
    health_gain: float = 0.0
    cost: float = 0.0
    affordable: bool = True
    target_health: float = 0.0

    @property
    def empty(self) -> bool:
        return self.health_gain <= 1e-6


def plan_refuel(state: VehicleState, money: float, settings: FuelSettings) -> RefuelPlan:
    """Quanto dá para abastecer com o dinheiro que o CJ tem."""
    missing = state.free_space()
    if missing <= 1e-6:
        return RefuelPlan()
    price = max(0.0, settings.price_per_liter)
    if price <= 0:
        return RefuelPlan(liters=missing, cost=0.0)
    affordable_liters = max(0.0, money) / price
    liters = min(missing, affordable_liters)
    plan = RefuelPlan(liters=liters, cost=liters * price, affordable=liters >= missing - 1e-6)
    if liters <= 1e-6:
        plan.liters = 0.0
        plan.cost = 0.0
        plan.affordable = False
    return plan


def plan_repair(
    health: float,
    max_health: float,
    money: float,
    settings: FuelSettings,
) -> RepairPlan:
    """Quanto de lataria/engine dá para recuperar com o dinheiro disponível."""
    health = max(0.0, min(float(health), float(max_health)))
    missing = float(max_health) - health
    if missing <= 1e-3:
        return RepairPlan(target_health=health)
    price = max(0.0, settings.repair_price_per_health)
    if price <= 0:
        return RepairPlan(health_gain=missing, cost=0.0, target_health=max_health)
    affordable_points = max(0.0, money) / price
    gain = min(missing, affordable_points)
    if gain <= 1e-3:
        return RepairPlan(target_health=health, affordable=False)
    return RepairPlan(
        health_gain=gain,
        cost=gain * price,
        affordable=gain >= missing - 1e-3,
        target_health=health + gain,
    )


def describe_fuel_bar(fraction: float, width: int = 20) -> str:
    """Barra de texto para o HUD de console."""
    fraction = max(0.0, min(1.0, float(fraction)))
    filled = int(round(fraction * width))
    return "[" + "#" * filled + "." * (width - filled) + "]"


def fmt_money(value: float) -> str:
    return f"${value:,.0f}".replace(",", ".")
