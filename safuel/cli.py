"""Interface de linha de comando do safuel.

    safuel doctor                     # o PINE está falando comigo?
    safuel calibrate speed            # acha o endereço da velocidade
    safuel station capture Posto_LS   # marca um posto onde o carro está
    safuel run                        # liga o mod (janela flutuante)
    safuel demo                       # mostra o mod rodando sem jogo nenhum
"""

from __future__ import annotations

import argparse
import json
import sys
import time
from dataclasses import dataclass, field, fields
from pathlib import Path
from typing import Dict, List, Optional, Tuple

from . import __version__
from .addresses import DEFAULT_PATH as DEFAULT_ADDRESSES, AddressBook, AddressError
from .hud import make_hud
from .iso import open_iso
from .memory import Mem, TYPE_FORMAT
from .mod import FuelMod, ModConfig
from .physics import FuelSettings
from .pine import PineClient, PineError, PineGameNotRunning, PineNotConnected
from .scan import EE_RAM_END, EE_RAM_START, Narrower
from .stations import (
    DEFAULT_PATH as DEFAULT_STATIONS,
    KIND_BOTH,
    KIND_FUEL,
    KIND_SERVICE,
    Station,
    StationBook,
)

CONFIG_PATH = Path("config.json")


# ---------------------------------------------------------------------------
# Configuração
# ---------------------------------------------------------------------------
def load_config(path: Optional[Path] = CONFIG_PATH) -> Tuple[FuelSettings, ModConfig]:
    settings = FuelSettings()
    config = ModConfig()
    if path and Path(path).exists():
        raw = json.loads(Path(path).read_text(encoding="utf-8"))
        _apply(raw.get("fuel") or {}, settings)
        _apply(raw.get("mod") or {}, config)
        if config.state_path:
            config.state_path = Path(config.state_path)
    return settings, config


def _apply(data: dict, target) -> None:
    valid = {f.name for f in fields(target)}
    for key, value in data.items():
        if key in valid:
            setattr(target, key, value)
        else:
            print(f"config: ignorando chave desconhecida '{key}'", file=sys.stderr)


# ---------------------------------------------------------------------------
# Utilidades de conexão
# ---------------------------------------------------------------------------
def connection_kwargs(args) -> dict:
    """Traduz ``--host/--port/--socket`` em opções do cliente PINE.

    Regras: ``--socket caminho`` força unix; ``--socket auto`` (ou nada) usa o
    padrão do sistema; ``--host``/``--port`` forçam TCP.
    """
    kwargs = {}
    socket_opt = getattr(args, "socket", None)
    host = getattr(args, "host", None)
    port = getattr(args, "port", None)
    if socket_opt and socket_opt != "auto":
        kwargs["socket_path"] = socket_opt
        kwargs["auto_socket"] = False
        return kwargs
    if host:
        kwargs["host"] = host
    if port:
        kwargs["port"] = port
    if socket_opt == "auto":
        kwargs["auto_socket"] = True
        kwargs["socket_path"] = None
    elif host or port:
        # usuário pediu TCP explicitamente
        kwargs["auto_socket"] = False
        kwargs["socket_path"] = None
    return kwargs


def open_mem(args) -> Tuple[PineClient, Mem]:
    pine = PineClient(**connection_kwargs(args))
    try:
        pine.connect()
    except PineNotConnected:
        raise
    return pine, Mem(pine)


def parse_int(text: str) -> int:
    return int(text, 0)


# ---------------------------------------------------------------------------
# doctor
# ---------------------------------------------------------------------------
def cmd_doctor(args) -> int:
    ok = True
    print(f"safuel {__version__}  ·  Python {sys.version.split()[0]}")
    pine = PineClient(**connection_kwargs(args))
    where = pine.socket_path or f"{pine.host}:{pine.port}"
    print(f"endpoint PINE: {where}")
    try:
        pine.connect()
    except PineNotConnected as exc:
        print(f"  [x] {exc}")
        print("\nDica: no PCSX2 abra Configurações > Avançado e marque 'Enable PINE Server'.")
        print("      No Windows o PINE só escuta em 127.0.0.1 (porta 28011).")
        return 2
    print("  [ok] conectado ao PINE")
    try:
        info = pine.info()
        print(f"  PCSX2 versão: {'.'.join(str(p) for p in info.version) or '?'}")
        print(f"  jogo: {info.title or '?'}  ({info.game_id or 'sem ID'})")
        print(f"  estado: {info.status_name}")
        if info.status != 0:
            print("  [!] o jogo não está rodando: inicie o GTA SA antes de calibrar/usar o mod")
    except PineError as exc:
        print(f"  [!] metadados indisponíveis: {exc}")

    book = AddressBook.load(args.addresses)
    print(f"\naddresses.json ({args.addresses}):")
    print(book.describe())
    missing = book.missing()
    if missing:
        ok = False
        print(f"  [x] faltam campos obrigatórios: {', '.join(missing)}")
        print("      rode: safuel calibrate <campo>   (ex: safuel calibrate speed)")
    else:
        print("  [ok] todos os campos obrigatórios calibrados")
        mem = Mem(pine)
        try:
            ptr = book.read_or("player_vehicle", mem, 0)
            print(f"  leitura de teste: player_vehicle = 0x{int(ptr):08X}"
                  f"{'  (a pé)' if not ptr else ''}")
            for name in ("vehicle_speed", "vehicle_health"):
                value = book.read(name, mem)
                print(f"  {name:15s} = {value}")
        except PineError as exc:
            print(f"  [x] falha lendo memória: {exc}")
            ok = False

    stations = StationBook.load(args.stations)
    print(f"\nstations.json ({args.stations}): {len(stations)} posto(s)")
    print(stations.describe())
    if not len(stations):
        print("  [!] nenhum posto: use 'safuel station capture NOME' com o carro parado no posto")
    return 0 if ok else 1


# ---------------------------------------------------------------------------
# read / write
# ---------------------------------------------------------------------------
def cmd_read(args) -> int:
    pine, mem = open_mem(args)
    address = parse_int(args.address)
    if args.count > 1:
        values = mem.read_many([address + i * mem_width(args.type) for i in range(args.count)], args.type)
        print(" ".join(str(v) for v in values))
    else:
        print(mem.read(address, args.type))
    pine.close()
    return 0


def mem_width(kind: str) -> int:
    return {"u8": 1, "i8": 1, "u16": 2, "i16": 2, "u32": 4, "i32": 4, "f32": 4,
            "u64": 8, "i64": 8, "f64": 8}[kind]


def cmd_write(args) -> int:
    pine, mem = open_mem(args)
    address = parse_int(args.address)
    value = float(args.value) if args.type.startswith("f") else parse_int(args.value)
    mem.write(address, value, args.type)
    print(f"0x{address:08X} <- {value} ({args.type})")
    pine.close()
    return 0


# ---------------------------------------------------------------------------
# scan
# ---------------------------------------------------------------------------
def cmd_scan(args) -> int:
    pine, mem = open_mem(args)
    start = parse_int(args.start) if args.start else EE_RAM_START
    end = parse_int(args.end) if args.end else EE_RAM_END
    print(f"varrendo 0x{start:08X}-0x{end:08X} ({args.kind})...")
    began = time.time()
    narrower = Narrower.search(
        mem, args.kind, start, end,
        equal=args.equal, lo=args.lo, hi=args.hi,
        tol=args.tol,
    )
    print(f"{len(narrower)} candidato(s) em {time.time()-began:.1f}s")
    for action in args.narrow or []:
        input(f"[{action}] ajuste o jogo e aperte Enter... ")
        filters = {
            "changed": action == "changed",
            "unchanged": action == "unchanged",
            "increased": action == "increased",
            "decreased": action == "decreased",
        }
        if action in ("unchanged", "equal"):
            filters.pop("changed", None)
            filters = {"changed": False}
        narrower.filter(**{k: v for k, v in filters.items() if k})
        print(narrower.describe(limit=args.limit))
    if not (args.narrow or []):
        print(narrower.describe(limit=args.limit))
    if args.watch:
        watch_candidates(mem, narrower, args.kind)
    pine.close()
    return 0


def watch_candidates(mem: Mem, narrower: Narrower, kind: str, rounds: Optional[int] = None) -> None:
    """Mostra os candidatos atualizando ao vivo (Ctrl+C para sair)."""
    count = 0
    try:
        while rounds is None or count < rounds:
            values = narrower.refresh()
            print("\r" + " " * 79 + "\r", end="")
            parts = [
                f"0x{addr:08X}={value:10.3f}" if kind.startswith("f") else f"0x{addr:08X}={int(value)}"
                for addr, value in list(zip(narrower.addresses, values))[:6]
            ]
            print("  " + " | ".join(parts), end="", flush=True)
            count += 1
            time.sleep(1.0)
    except KeyboardInterrupt:
        print()


# ---------------------------------------------------------------------------
# calibrate
# ---------------------------------------------------------------------------
@dataclass
class Step:
    prompt: str
    filters: dict = field(default_factory=dict)


@dataclass
class Recipe:
    field: str
    title: str
    intro: List[str]
    kind: str
    search: dict
    steps: List[Step]
    note: str = ""


RECIPES: Dict[str, Recipe] = {
    "speed": Recipe(
        field="vehicle_speed",
        title="velocidade do veículo",
        intro=[
            "Vamos achar o float que guarda a velocidade do carro.",
            "Entre num carro e fique PARADO, no chão (não em rampa).",
        ],
        kind="f32",
        search={"lo": -1.0, "hi": 400.0},
        steps=[
            Step("Acelere e mantenha o carro entre 30 e 70 km/h; aperte Enter",
                 {"lo": 25.0, "hi": 95.0}),
            Step("Freie até parar COMPLETAMENTE (0 km/h); aperte Enter",
                 {"equal": 0.0, "tol": 0.05}),
            Step("Acelere de novo e pare em 40 km/h mais ou menos; aperte Enter",
                 {"lo": 20.0, "hi": 70.0}),
        ],
        note="O valor certo volta a 0 quando o carro para e acompanha o velocímetro.",
    ),
    "health": Recipe(
        field="vehicle_health",
        title="vida do veículo",
        intro=[
            "Vamos achar o float da vida do carro (começa em 1000).",
            "Pegue um carro NOVO (recém saído de uma garagem/posto) e não bata nele.",
        ],
        kind="f32",
        search={"equal": 1000.0, "tol": 0.01},
        steps=[
            Step("Bata o carro em alguma coisa (perca vida); aperte Enter",
                 {"decreased": True}),
            Step("Bata mais um pouco; aperte Enter", {"decreased": True}),
        ],
        note="Normalmente fica perto do endereço da velocidade (mesmo struct).",
    ),
    "money": Recipe(
        field="player_money",
        title="dinheiro do CJ",
        intro=[
            "Vamos achar o dinheiro (i32). Anote quanto você tem agora.",
            "Dica: use o valor exato que aparece no canto da tela.",
        ],
        kind="i32",
        search={"equal": None},  # preenchido em tempo de execução
        steps=[
            Step("Gaste um pouco de dinheiro (compre algo/táxi); aperte Enter",
                 {"decreased": True}),
            Step("Ganhe ou gaste mais dinheiro; aperte Enter", {"changed": True}),
        ],
    ),
    "position": Recipe(
        field="vehicle_pos",
        title="posição do veículo (X)",
        intro=[
            "A posição é o que permite reconhecer o posto por distância.",
            "Entre num carro e fique parado.",
        ],
        kind="f32",
        search={"lo": -4000.0, "hi": 4000.0},
        steps=[
            Step("Ande uns 200 metros em linha reta e pare; aperte Enter", {"changed": True}),
            Step("Ande mais um pouco e pare; aperte Enter", {"changed": True}),
            Step("Fique parado 5 segundos; aperte Enter", {"changed": False}),
        ],
        note="X e Y são vizinhos (4 bytes de diferença); Z fica logo depois.",
    ),
    "vehicle_ptr": Recipe(
        field="player_vehicle",
        title="ponteiro do veículo do jogador",
        intro=[
            "Esse é o campo mais importante: um u32 que aponta pro carro atual.",
            "Ele é 0 quando o CJ está a pé. Entre num carro agora.",
        ],
        kind="u32",
        search={"lo": EE_RAM_START, "hi": EE_RAM_END},
        steps=[
            Step("Saia do carro (CJ a pé); aperte Enter", {"equal": 0}),
            Step("Entre no carro de novo; aperte Enter", {"lo": EE_RAM_START, "hi": EE_RAM_END}),
            Step("Saia e entre mais uma vez; aperte Enter", {"lo": EE_RAM_START, "hi": EE_RAM_END}),
        ],
        note="Depois de calibrar, os outros campos ficam na janela de memória do struct.",
    ),
}


def cmd_calibrate(args) -> int:
    name = args.recipe
    if name not in RECIPES:
        print(f"receita desconhecida '{name}'. Opções: {', '.join(RECIPES)}")
        return 2
    recipe = RECIPES[name]
    pine, mem = open_mem(args)
    book = AddressBook.load(args.addresses)

    print(f"== calibrando {recipe.title} ==")
    for line in recipe.intro:
        print("  " + line)
    print()

    kind = recipe.kind
    search = dict(recipe.search)
    start, end = EE_RAM_START, EE_RAM_END
    if args.window and book.has(args.window):
        base = book.resolve(args.window, mem)
        start = max(EE_RAM_START, base + args.window_start)
        end = min(EE_RAM_END, base + args.window_end)
        print(f"varrendo a janela de {args.window}: 0x{start:08X}-0x{end:08X}")
    if name == "money" and search.get("equal") is None:
        raw = input("quanto dinheiro o CJ tem agora? ").strip()
        search["equal"] = int(raw.replace(".", "").replace(",", "") or 0)

    tol = search.pop("tol", 1e-4)
    began = time.time()
    narrower = Narrower.search(mem, kind, start, end, tol=tol, **search)
    print(f"  {len(narrower)} candidato(s) ({time.time()-began:.1f}s)")
    if not narrower:
        print("  nenhum candidato: confira as instruções e tente de novo")
        return 1

    for index, step in enumerate(recipe.steps, start=1):
        input(f"  passo {index}: {step.prompt}... ")
        filters = dict(step.filters)
        filters.setdefault("tol", tol)
        narrower.filter(kind=kind, **filters)
        print(f"  -> {len(narrower)} candidato(s)")

    if not narrower:
        print("nada sobrou — recomece a calibração com o jogo num estado mais estável")
        return 1

    address = pick_candidate(mem, narrower, kind, recipe)
    if address is None:
        print("cancelado")
        return 1
    book.set_address(recipe.field, address, kind, recipe.title)
    if recipe.field == "player_vehicle":
        # aproveita e sugere os campos que podem ser derivados do ponteiro
        print("  dica: agora dá para calibrar vida/velocidade/posição dentro do struct com")
        print("        safuel calibrate health --window player_vehicle --window-start 0 --window-end 0x1000")
    target = book.save(args.addresses)
    print(f"salvo em {target}: {recipe.field} = 0x{address:08X} ({kind})")
    if recipe.note:
        print(f"  obs: {recipe.note}")
    pine.close()
    return 0


def pick_candidate(mem: Mem, narrower: Narrower, kind: str, recipe: Recipe) -> Optional[int]:
    """Lista candidatos com valor ao vivo e deixa o jogador escolher."""
    if len(narrower) == 1:
        value = narrower.refresh()[0]
        print(f"  único candidato: 0x{narrower.addresses[0]:08X} = {value}")
        return narrower.addresses[0]
    if len(narrower) > 40:
        print(f"  ainda são {len(narrower)} — vou mostrar os 12 primeiros "
              "(se o alvo não estiver na lista, rode de novo com mais passos)")
    while True:
        values = narrower.refresh()
        print("\n  idx  endereço     valor")
        limit = min(12, len(narrower))
        for index in range(limit):
            print(f"  {index:3d}  0x{narrower.addresses[index]:08X}  {values[index]:>12.3f}"
                  if kind.startswith("f") else
                  f"  {index:3d}  0x{narrower.addresses[index]:08X}  {int(values[index]):>12d}")
        answer = input("  número para escolher, Enter para atualizar, q para sair: ").strip().lower()
        if answer in ("q", "quit", "sair"):
            return None
        if answer == "":
            continue
        try:
            pick = int(answer)
        except ValueError:
            print("  digite um número")
            continue
        if 0 <= pick < len(narrower):
            return narrower.addresses[pick]
        print("  índice fora da lista")


# ---------------------------------------------------------------------------
# station
# ---------------------------------------------------------------------------
def cmd_station(args) -> int:
    book = StationBook.load(args.stations)
    if args.station_cmd == "list":
        print(f"{len(book)} posto(s) em {args.stations}")
        print(book.describe())
        return 0
    if args.station_cmd == "remove":
        if book.remove(args.name):
            book.save(args.stations)
            print(f"removido '{args.name}'")
            return 0
        print(f"não achei '{args.name}'")
        return 1
    if args.station_cmd == "add":
        station = Station(
            name=args.name, x=float(args.x), y=float(args.y), z=float(args.z or 0.0),
            radius=float(args.radius), kind=args.kind,
        )
        try:
            book.add(station, replace=args.replace)
        except ValueError as exc:
            print(exc)
            return 1
        book.save(args.stations)
        print(f"salvo: {station}")
        return 0
    if args.station_cmd == "capture":
        pine, mem = open_mem(args)
        addresses = AddressBook.load(args.addresses)
        if addresses.missing(("vehicle_pos",)):
            print("posição não calibrada: rode 'safuel calibrate position' primeiro")
            return 1
        x = addresses.read_or("vehicle_pos", mem, 0.0)
        y = addresses.read_or("vehicle_pos_y", mem, 0.0)
        z = addresses.read_or("vehicle_pos_z", mem, 0.0)
        if abs(x) < 1e-6 and abs(y) < 1e-6:
            print("posição lida é (0,0) — o carro está a pé ou o endereço está errado")
            return 1
        station = Station(
            name=args.name, x=x, y=y, z=z, radius=float(args.radius), kind=args.kind
        )
        book.add(station, replace=args.replace)
        book.save(args.stations)
        print(f"salvo: {station}")
        pine.close()
        return 0
    return 2


# ---------------------------------------------------------------------------
# run / demo
# ---------------------------------------------------------------------------
def cmd_run(args) -> int:
    settings, config = load_config(args.config)
    if args.dry_run:
        config.dry_run = True
    if args.rate:
        config.rate_hz = args.rate
    if args.price is not None:
        settings.price_per_liter = args.price
    if args.profile:
        config.profile_override = args.profile
    config.verbose = args.verbose

    book = AddressBook.load(args.addresses)
    missing = book.missing()
    if missing and not args.force:
        print(f"endereços faltando: {', '.join(missing)}")
        print("rode 'safuel doctor' e 'safuel calibrate <campo>' antes de usar o mod")
        return 1
    stations = StationBook.load(args.stations)

    pine = PineClient(**connection_kwargs(args))
    try:
        pine.connect()
    except PineNotConnected as exc:
        print(exc)
        return 2
    info = pine.info()
    if info.status != 0:
        print(f"o jogo não está rodando (estado: {info.status_name}). Inicie o GTA SA.")
        return 2
    mem = Mem(pine)
    mod = FuelMod(mem, book, stations, settings, config)
    if not len(stations):
        print("[!] nenhum posto cadastrado: o carro vai ficar sem combustível sem poder abastecer")

    hud = make_hud(args.hud, alpha=args.alpha)
    print(f"jogo: {info.title or '?'} · {len(book.fields)} campos · "
          f"{len(stations)} posto(s){' · DRY-RUN' if config.dry_run else ''}")
    if config.dry_run:
        print("dry-run: nada será escrito na memória do jogo")
    try:
        mod.run(hud=hud, max_steps=None if not args.seconds else int(args.seconds * config.rate_hz))
    finally:
        pine.close()
        save_fuel_state(mod)
    return 0


def save_fuel_state(mod: FuelMod) -> None:
    path = mod.config.state_path
    if not path:
        return
    data = {
        f"0x{key:08X}": {
            "liters": round(state.liters, 2),
            "km_since_service": round(state.km_since_service, 2),
            "total_km": round(state.total_km, 2),
            "profile": state.profile.kind,
        }
        for key, state in mod.states.items()
    }
    try:
        Path(path).write_text(json.dumps(data, indent=2) + "\n", encoding="utf-8")
    except OSError as exc:
        print(f"não consegui salvar o estado do combustível: {exc}", file=sys.stderr)


def cmd_demo(args) -> int:
    """Roda o mod contra o 'jogo' sintético (sem ISO, sem PCSX2)."""
    from .mock_server import MockGame, MockPineServer

    settings, config = load_config(args.config)
    config.dry_run = args.dry_run
    if args.rate:
        config.rate_hz = args.rate
    config.verbose = args.verbose
    if args.price is not None:
        settings.price_per_liter = args.price
    # tanque menor e preço alto para a demo ficar interessante rápido
    settings.time_scale = args.time_scale

    game = MockGame()
    server = MockPineServer(game)
    port = server.start()
    game.start(hz=20.0)
    book = game.address_book()
    stations = game.station_book()
    print(f"jogo de mentira no ar em 127.0.0.1:{port}")
    print(f"carro simulado a ~55 km/h, circuito com um posto em (0, 0), "
          f"tempo do tanque acelerado {settings.time_scale:g}x")
    try:
        pine = PineClient.tcp(port=port)
        pine.connect()
        mem = Mem(pine)
        mod = FuelMod(mem, book, stations, settings, config)
        hud = make_hud(args.hud, alpha=args.alpha)
        steps = None if not args.seconds else int(args.seconds * config.rate_hz)
        mod.run(hud=hud, max_steps=steps)
        pine.close()
    except KeyboardInterrupt:
        pass
    finally:
        game.stop()
        server.stop()
    return 0


# ---------------------------------------------------------------------------
# iso (patch de arquivo dentro da ISO — funciona no iPhone via a-Shell)
# ---------------------------------------------------------------------------
PS2_SERIAL_PREFIXES = {
    "SLUS": "NTSC-U (América)",
    "SLES": "PAL (Europa)",
    "SLPS": "NTSC-J (Japão)",
    "SLPM": "NTSC-J (Japão)",
    "SCUS": "NTSC-U (América)",
    "SCES": "PAL (Europa)",
    "SLKA": "NTSC-K (Coreia)",
}


def cmd_iso(args) -> int:
    path = Path(args.iso)
    if args.iso_cmd == "list":
        with open_iso(path) as iso:
            print(iso.summary())
            for entry in iso.entries:
                if not args.all and entry.track != "":
                    continue  # por padrão mostra só a árvore que o PS2 lê
                if args.filter and args.filter.upper() not in entry.path.upper():
                    continue
                print(f"  {entry}")
        return 0

    if args.iso_cmd == "check":
        with open_iso(path) as iso:
            print(iso.summary())
            ok = True
            cnf = iso.find("SYSTEM.CNF")
            if cnf is None:
                print("  [x] SYSTEM.CNF não encontrado — não parece um disco de PS2")
                ok = False
            else:
                text = iso.read_file(cnf).decode("latin-1", "replace")
                boot = ""
                for line in text.splitlines():
                    if "BOOT2" in line.upper():
                        boot = line.split("=", 1)[-1].strip()
                print(f"  [ok] SYSTEM.CNF: BOOT2 = {boot or '(?)'}")
            exe = None
            for entry in iso.files():
                if entry.name.upper().startswith(tuple(PS2_SERIAL_PREFIXES)):
                    exe = entry
                    break
            if exe is None:
                print("  [!] não achei o executável (SLUS/SLES/…) na raiz")
            else:
                prefix = exe.name[:4].upper()
                region = PS2_SERIAL_PREFIXES.get(prefix, "?")
                print(f"  [ok] executável: {exe.name} ({exe.size:,} bytes) — {region}")
                print("       esse serial é o que o PCSX2 mostra no 'doctor'")
            main = iso.find("DATA/MAIN.SCM")
            if main is None:
                print("  [!] DATA/MAIN.SCM não encontrado")
                ok = False
            else:
                print(f"  [ok] DATA/MAIN.SCM: {main.size:,} bytes em {main.sectors} setor(es) "
                      f"(LBA {main.lba})")
                print(f"       → o seu main.scm modificado precisa ter <= {main.size:,} bytes")
            for name in ("DATA/SCRIPT.IMG", "DATA/ANIM/ANIMGRP.DAT"):
                entry = iso.find(name)
                if entry is not None:
                    print(f"  [ok] {name}: {entry.size:,} bytes")
        return 0 if ok else 1

    if args.iso_cmd == "extract":
        with open_iso(path) as iso:
            entry = iso.find(args.name)
            if entry is None:
                print(f"{args.name} não existe na ISO")
                return 1
            destination = Path(args.out) if args.out else Path(entry.name)
            iso.extract(args.name, destination)
            print(f"extraído: {args.name} -> {destination} ({entry.size:,} bytes)")
        return 0

    if args.iso_cmd == "replace":
        source = Path(args.file)
        if not source.exists():
            print(f"arquivo não encontrado: {source}")
            return 1
        data = source.read_bytes()
        with open_iso(path, writable=True) as iso:
            entry = iso.find(args.name)
            if entry is None:
                print(f"{args.name} não existe na ISO")
                return 1
            delta = len(data) - entry.size
            print(f"original: {entry.size:,} bytes · novo: {len(data):,} bytes "
                  f"({'%+d' % delta})")
            if delta > 0:
                print("o arquivo novo é MAIOR que o original. O PS2 valida tamanho de "
                      "vários arquivos e pode travar no boot.")
                if not args.force:
                    print("abortado (use --force se você sabe o que está fazendo)")
                    return 1
            iso.replace(args.name, data)
            if iso.verify(args.name, data):
                print(f"[ok] {args.name} trocado no lugar (nenhum LBA movido) e conferido por hash")
            else:
                print("[x] a verificação por hash falhou — restaure o backup!")
                return 1
        return 0

    return 2


# ---------------------------------------------------------------------------
# montagem do parser
# ---------------------------------------------------------------------------
def add_connection_options(parser: argparse.ArgumentParser) -> None:
    parser.add_argument("--host", default=None, help="host do PINE (TCP, padrão 127.0.0.1)")
    parser.add_argument("--port", type=int, default=None, help="porta/slot do PINE (padrão 28011)")
    parser.add_argument("--socket", default=None,
                        help="caminho do socket unix (Linux/macOS); use '--socket auto' para o padrão")


def add_path_options(parser: argparse.ArgumentParser) -> None:
    parser.add_argument("--addresses", default=str(DEFAULT_ADDRESSES), help="arquivo de endereços")
    parser.add_argument("--stations", default=str(DEFAULT_STATIONS), help="arquivo de postos")
    parser.add_argument("--config", default=str(CONFIG_PATH), help="arquivo de configuração")


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        prog="safuel",
        description="Combustível + manutenção para GTA: San Andreas (PS2) via PCSX2/PINE",
    )
    parser.add_argument("--version", action="version", version=f"safuel {__version__}")
    sub = parser.add_subparsers(dest="command", required=True)

    p = sub.add_parser("doctor", help="diagnóstico de conexão, endereços e postos")
    add_connection_options(p)
    add_path_options(p)
    p.set_defaults(func=cmd_doctor)

    p = sub.add_parser("read", help="lê um valor da memória")
    add_connection_options(p)
    p.add_argument("address")
    p.add_argument("--type", default="u32", choices=sorted(TYPE_FORMAT))
    p.add_argument("--count", type=int, default=1)
    p.set_defaults(func=cmd_read)

    p = sub.add_parser("write", help="escreve um valor na memória (cuidado!)")
    add_connection_options(p)
    p.add_argument("address")
    p.add_argument("value")
    p.add_argument("--type", default="u32", choices=sorted(TYPE_FORMAT))
    p.set_defaults(func=cmd_write)

    p = sub.add_parser("scan", help="procura valores na memória (estilo Cheat Engine)")
    add_connection_options(p)
    p.add_argument("--kind", default="f32", choices=sorted(TYPE_FORMAT))
    p.add_argument("--equal", type=float, default=None)
    p.add_argument("--lo", type=float, default=None)
    p.add_argument("--hi", type=float, default=None)
    p.add_argument("--tol", type=float, default=1e-4)
    p.add_argument("--narrow", nargs="*", choices=["changed", "unchanged", "increased", "decreased"],
                   help="filtros interativos, um por Enter")
    p.add_argument("--start", default=None)
    p.add_argument("--end", default=None)
    p.add_argument("--limit", type=int, default=20)
    p.add_argument("--watch", action="store_true", help="mostra os candidatos ao vivo no fim")
    p.set_defaults(func=cmd_scan)

    p = sub.add_parser("calibrate", help="assistente para achar um endereço do jogo")
    add_connection_options(p)
    add_path_options(p)
    p.add_argument("recipe", choices=sorted(RECIPES))
    p.add_argument("--window", default=None,
                   help="limita a busca ao redor de um campo já calibrado (ex: player_vehicle)")
    p.add_argument("--window-start", type=parse_int, default=0)
    p.add_argument("--window-end", type=parse_int, default=0x1000)
    p.set_defaults(func=cmd_calibrate)

    p = sub.add_parser("station", help="gerencia postos/oficinas")
    add_connection_options(p)
    add_path_options(p)
    station_sub = p.add_subparsers(dest="station_cmd", required=True)

    q = station_sub.add_parser("list", help="lista os postos")
    q.set_defaults(func=cmd_station)

    for name, help_text in (("capture", "salva a posição atual do carro como um posto"),
                            ("add", "cadastra um posto com coordenadas manuais")):
        q = station_sub.add_parser(name, help=help_text)
        q.add_argument("name")
        if name == "add":
            q.add_argument("x", type=float)
            q.add_argument("y", type=float)
            q.add_argument("--z", type=float, default=0.0)
        q.add_argument("--radius", type=float, default=14.0)
        q.add_argument("--kind", default=KIND_BOTH, choices=[KIND_FUEL, KIND_SERVICE, KIND_BOTH])
        q.add_argument("--replace", action="store_true")
        q.set_defaults(func=cmd_station)

    q = station_sub.add_parser("remove", help="remove um posto")
    q.add_argument("name")
    q.set_defaults(func=cmd_station)

    p = sub.add_parser("iso", help="ler/patchear arquivos dentro da ISO do PS2 (sem deps)")
    iso_sub = p.add_subparsers(dest="iso_cmd", required=True)
    iso_sub.add_parser("check", help="confere se a ISO é de PS2 e mostra serial/região").add_argument(
        "iso")
    q = iso_sub.add_parser("list", help="lista os arquivos da ISO")
    q.add_argument("iso")
    q.add_argument("--filter", default=None, help="mostra só caminhos que contenham esse texto")
    q.add_argument("--all", action="store_true", help="inclui a árvore Joliet (nomes duplicados)")
    q = iso_sub.add_parser("extract", help="extrai um arquivo da ISO")
    q.add_argument("iso")
    q.add_argument("name", help="caminho dentro da ISO, ex: DATA/MAIN.SCM")
    q.add_argument("-o", "--out", default=None)
    q = iso_sub.add_parser("replace", help="troca um arquivo da ISO no lugar (sem crescer)")
    q.add_argument("iso")
    q.add_argument("name", help="caminho dentro da ISO, ex: DATA/MAIN.SCM")
    q.add_argument("--file", required=True, help="arquivo local com o novo conteúdo")
    q.add_argument("--force", action="store_true", help="permite arquivo maior (risco de travar)")
    for iso_sub_parser in iso_sub.choices.values():
        iso_sub_parser.set_defaults(func=cmd_iso)

    p = sub.add_parser("run", help="liga o mod (precisa do PCSX2 com o jogo rodando)")
    add_connection_options(p)
    add_path_options(p)
    p.add_argument("--dry-run", action="store_true", help="não escreve nada na memória")
    p.add_argument("--hud", default="auto", choices=["auto", "window", "tk", "console", "text", "none", "null"])
    p.add_argument("--alpha", type=float, default=0.86)
    p.add_argument("--rate", type=float, default=None, help="quadros por segundo (padrão 20)")
    p.add_argument("--price", type=float, default=None, help="preço do litro")
    p.add_argument("--profile", default=None, help="força um perfil de veículo (sedan, sports...)")
    p.add_argument("--seconds", type=float, default=None, help="roda só por N segundos")
    p.add_argument("--verbose", action="store_true")
    p.add_argument("--force", action="store_true", help="roda mesmo com endereços faltando")
    p.set_defaults(func=cmd_run)

    p = sub.add_parser("demo", help="demonstração com um jogo simulado (sem ISO nem PCSX2)")
    add_path_options(p)
    p.add_argument("--dry-run", action="store_true")
    p.add_argument("--hud", default="auto", choices=["auto", "window", "tk", "console", "text", "none", "null"])
    p.add_argument("--alpha", type=float, default=0.9)
    p.add_argument("--rate", type=float, default=None)
    p.add_argument("--price", type=float, default=None)
    p.add_argument("--seconds", type=float, default=None)
    p.add_argument("--time-scale", type=float, default=12.0,
                   help="acelera o tempo do tanque na demo (padrão 12x)")
    p.add_argument("--verbose", action="store_true")
    p.set_defaults(func=cmd_demo)

    return parser


def main(argv: Optional[List[str]] = None) -> int:
    parser = build_parser()
    args = parser.parse_args(argv)
    try:
        return int(args.func(args) or 0)
    except PineNotConnected as exc:
        print(f"PINE: {exc}", file=sys.stderr)
        return 2
    except PineGameNotRunning as exc:
        print(f"PINE: {exc}", file=sys.stderr)
        return 2
    except (AddressError, ValueError, FileNotFoundError) as exc:
        print(f"erro: {exc}", file=sys.stderr)
        return 1
    except KeyboardInterrupt:
        print("\ninterrompido")
        return 130


if __name__ == "__main__":  # pragma: no cover
    raise SystemExit(main())
