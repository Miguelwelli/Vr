"""Tabela (opcional) de modelos de veículo -> perfil de consumo.

Só é usada se o campo ``vehicle_model`` estiver calibrado em ``addresses.json``
(um u16 com o ID do modelo, igual ao ID usado nos arquivos ``vehicles.ide``).
Sem ele, o mod usa o perfil ``default``.

A tabela cobre só modelos conhecidos; qualquer ID fora dela cai no perfil
padrão. Se o seu jogo reportar IDs diferentes (algumas revisões de PS2 mudam
IDs de objetos), o pior que acontece é o tanque ficar no tamanho padrão.
"""

from __future__ import annotations

from typing import Dict, Optional

from .physics import VehicleProfile, profile_for

#: ID do modelo -> tipo de perfil (ver ``safuel.physics.PROFILES``)
MODEL_PROFILES: Dict[int, str] = {
    # compactos / populares
    400: "suv",  # Landstalker
    404: "compact",  # Perennial
    405: "sedan",  # Sentinel
    410: "compact",  # Manana
    413: "van",  # Pony
    418: "van",  # Moonbeam
    419: "sedan",  # Esperanto
    420: "sedan",  # Taxi
    422: "suv",  # Bobcat
    426: "sedan",  # Premier
    438: "sedan",  # Cabbie
    439: "sedan",  # Stallion
    442: "sedan",  # Romero (rabecão)
    445: "sedan",  # Admiral
    458: "sedan",  # Solair
    467: "sedan",  # Glendale
    475: "muscle",  # Sabre
    477: "sports",  # ZR-350
    492: "sedan",  # Greenwood
    496: "muscle",  # Blista Compact
    507: "sedan",  # Elegant
    516: "sedan",  # Nebula
    517: "sedan",  # Majestic
    526: "compact",  # Fortune
    540: "sedan",  # Vincent
    542: "sedan",  # Sentinel (variante)
    546: "compact",  # Intruder
    547: "sedan",  # Primo
    550: "sedan",  # Sunrise
    551: "sedan",  # Merit
    558: "compact",  # Uranus
    559: "sports",  # Jester
    560: "sedan",  # Sultan
    561: "compact",  # Stratum
    562: "sports",  # Elegy
    565: "compact",  # Flash
    566: "sedan",  # Tahoma
    567: "muscle",  # Savanna
    575: "muscle",  # Broadway
    576: "muscle",  # Tornado
    # esportivos / muscle
    402: "muscle",  # Buffalo
    411: "sports",  # Infernus
    415: "sports",  # Cheetah
    429: "sports",  # Banshee
    451: "sports",  # Turismo
    494: "sports",  # Hotring
    502: "sports",  # Hotring
    503: "sports",  # Hotring
    541: "sports",  # Bullet
    # utilitários / picapes / SUVs
    412: "van",  # Voodoo (baú)
    414: "van",  # Mule
    456: "van",  # Yankee
    459: "van",  # Boxville
    482: "van",  # Burrito
    498: "van",  # Boxville
    499: "van",  # Benson
    609: "van",  # Boxville
    # pesados
    403: "truck",  # Linerunner
    406: "truck",  # Dumper
    408: "truck",  # Trashmaster
    431: "bus",  # Bus
    437: "bus",  # Coach
    455: "truck",  # Flatbed
    514: "truck",  # Tanker
    515: "truck",  # Roadtrain
    525: "truck",  # Towtruck
    530: "truck",  # Forklift
    # motos
    448: "bike",  # Pizzaboy
    461: "bike",  # PCJ-600
    462: "bike",  # Faggio
    463: "bike",  # Freeway
    468: "bike",  # Sanchez
    471: "bike",  # Quad
    521: "bike",  # FCR-900
    522: "bike",  # NRG-500
    581: "bike",  # BF-400
    586: "bike",  # Wayfarer
}

#: se o ID não estiver na tabela, usa este perfil
FALLBACK = "default"


def profile_for_model(model_id: int) -> Optional[VehicleProfile]:
    kind = MODEL_PROFILES.get(int(model_id))
    if kind is None:
        return None
    return profile_for(kind)
