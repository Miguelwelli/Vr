#!/usr/bin/env python3
"""Confere a geometria da tela inicial lendo as constantes de Launcher.java.

A tela é desenhada em coordenadas fixas de 1280 × 720. Um número trocado pode
encostar um texto no outro ou sair da margem segura da TV. Este script pega isso
sem precisar do SDK Android nem do APK.

Uso: python3 tools/check/layout.py
"""
import ast
import operator
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parents[2]
SRC = ROOT / "app/src/main/java/br/lume/tv"
W, H = 1280.0, 720.0
SAFE = 64.0  # margem segura horizontal usada pelo desenho

OPS = {ast.Add: operator.add, ast.Sub: operator.sub, ast.Mult: operator.mul,
       ast.Div: operator.truediv, ast.USub: operator.neg}


def evaluate(node, env):
    if isinstance(node, ast.Expression):
        return evaluate(node.body, env)
    if isinstance(node, ast.Constant):
        return float(node.value)
    if isinstance(node, ast.Name):
        return float(env[node.id])
    if isinstance(node, ast.IfExp):
        return evaluate(node.body, env) if evaluate(node.test, env) else evaluate(node.orelse, env)
    if isinstance(node, ast.Compare):
        left = evaluate(node.left, env)
        right = evaluate(node.comparators[0], env)
        op = node.ops[0]
        return float({ast.Eq: left == right, ast.Lt: left < right,
                      ast.LtE: left <= right, ast.Gt: left > right,
                      ast.GtE: left >= right}[type(op)])
    if isinstance(node, ast.BinOp) and type(node.op) in OPS:
        return OPS[type(node.op)](evaluate(node.left, env), evaluate(node.right, env))
    if isinstance(node, ast.UnaryOp) and type(node.op) in OPS:
        return OPS[type(node.op)](evaluate(node.operand, env))
    raise ValueError(ast.dump(node))


def split_top(body):
    """Divide `0, B = 1, C = 2` nas vírgulas de nível zero (respeita chaves)."""
    parts, depth, current = [], 0, ""
    for ch in body:
        if ch == "{":
            depth += 1
        elif ch == "}":
            depth -= 1
        if ch == "," and depth == 0:
            parts.append(current)
            current = ""
        else:
            current += ch
    parts.append(current)
    return [p.strip() for p in parts if p.strip()]


def load(name, env):
    """Lê as constantes estáticas numéricas do arquivo, resolvendo nomes já conhecidos."""
    text = (SRC / name).read_text(encoding="utf-8")
    pattern = re.compile(r"static final (?:float|int)(\[\])? (\w+)\s*=\s*([^;]+);")
    pairs = []
    for is_array, first, body in pattern.findall(text):
        if is_array:
            pairs.append((first, body))
            continue
        parts = split_top(body)
        pairs.append((first, parts[0]))
        for part in parts[1:]:
            if "=" in part:
                key, value = part.split("=", 1)
                pairs.append((key.strip(), value.strip()))
    for _ in range(6):
        for key, expr in pairs:
            if key in env:
                continue
            try:
                if expr.strip().startswith("{"):
                    env[key] = [evaluate(ast.parse(e.strip(), mode="eval"), env)
                                for e in split_top(expr.strip(" {}"))]
                else:
                    env[key] = evaluate(ast.parse(expr, mode="eval"), env)
            except (KeyError, ValueError, SyntaxError):
                continue
    return env


def main() -> int:
    env = {}
    load("Launcher.java", env)
    nc = load("NowControls.java", {})
    env.update({"N_" + k: v for k, v in nc.items()})
    for k in ("PREV", "PLAY", "NEXT", "OPEN"):
        env[k] = nc[k]
    # Expressões das funções que dão a posição e o raio dos controles.
    controls_src = (SRC / "NowControls.java").read_text(encoding="utf-8")
    env["_x"] = re.search(r"static int x\(int i\)\s*\{\s*return ([^;]+);", controls_src).group(1)
    env["_r"] = re.search(
        r"static int radius\(int i\)\s*\{\s*return ([^;]+);", controls_src).group(1)
    env["_r"] = re.sub(r"(\w+) == (\w+) \? ([\w.]+) : ([\w.]+)",
                       r"(\3 if \1 == \2 else \4)", env["_r"])

    checks = []

    def check(label, ok, detail=""):
        checks.append((label, bool(ok), detail))

    # topo esquerdo: três pílulas sem encostar
    for i in range(2):
        check(f"pílula {i} não encosta na {i + 1}",
              env["PILL_X"][i] + env["PILL_W"][i] < env["PILL_X"][i + 1],
              f"{env['PILL_X'][i] + env['PILL_W'][i]:.0f} < {env['PILL_X'][i + 1]:.0f}")
    check("pílulas dentro da margem esquerda", env["PILL_X"][0] >= SAFE)
    check("pílula Configurações termina antes do relógio",
          env["PILL_X"][2] + env["PILL_W"][2] < env["CLOCK_RIGHT"] - 150,
          f"{env['PILL_X'][2] + env['PILL_W'][2]:.0f} < {env['CLOCK_RIGHT'] - 150:.0f}")

    # topo direito: dois discos e o relógio
    check("disco de armazenamento dentro da margem direita",
          env["DISK_STORAGE"] + env["DISK_R"] <= W - SAFE + 1,
          f"{env['DISK_STORAGE'] + env['DISK_R']:.0f} <= {W - SAFE:.0f}")
    check("discos não se sobrepõem",
          env["DISK_WIFI"] + env["DISK_R"] < env["DISK_STORAGE"] - env["DISK_R"])
    check("relógio termina antes do disco de Wi-Fi",
          env["CLOCK_RIGHT"] < env["DISK_WIFI"] - env["DISK_R"])

    # tocando agora
    check("capa não encosta no texto", env["COVER_X"] + env["COVER_S"] < env["NOW_TEXT"],
          f"{env['COVER_X'] + env['COVER_S']:.0f} < {env['NOW_TEXT']:.0f}")
    check("capa dentro da margem esquerda", env["COVER_X"] >= SAFE)
    check("texto de 'Tocando agora' termina antes de 'Continuar assistindo'",
          env["NOW_RIGHT"] <= env["WATCH_X"], f"{env['NOW_RIGHT']:.0f} <= {env['WATCH_X']:.0f}")
    check("título acima do artista",
          env["EYEBROW_Y"] < env["TITLE_Y"] < env["SUB_Y"])
    # transporte e pílula Ouvir (NowControls: x(i) = 262 + 54 i, raios 21/26/21)
    def controls(expr, i):
        return evaluate(ast.parse(expr, mode="eval"), {**env, "i": float(i)})

    env["i"] = 0.0
    first = controls(env["_x"], 0) - controls(env["_r"], 0)
    last = controls(env["_x"], 2) + controls(env["_r"], 2)
    check("transporte começa depois da capa", first > env["COVER_X"] + env["COVER_S"],
          f"{first:.0f} > {env['COVER_X'] + env['COVER_S']:.0f}")
    check("transporte tem os três botões alinhados", controls(env["_x"], 1) > controls(env["_x"], 0))
    check("pílula Ouvir não encosta em Próxima", env["N_PILL_X"] - 6 > last,
          f"{env['N_PILL_X'] - 6:.0f} > {last:.0f}")
    check("pílula Ouvir dentro da coluna de texto",
          env["N_PILL_X"] + env["N_PILL_W"] <= env["NOW_RIGHT"],
          f"{env['N_PILL_X'] + env['N_PILL_W']:.0f} <= {env['NOW_RIGHT']:.0f}")
    check("anel de foco do transporte cabe acima da barra", env["N_Y"] + 32 < env["BAR_Y"],
          f"{env['N_Y'] + 32:.0f} < {env['BAR_Y']:.0f}")

    # barra de progresso
    check("barra dentro da margem direita", env["BAR_X"] + env["BAR_W"] <= W - SAFE + 1,
          f"{env['BAR_X'] + env['BAR_W']:.0f} <= {W - SAFE:.0f}")
    check("barra abaixo do transporte", env["BAR_Y"] > env["N_Y"] + 26)
    check("horários da barra acima do rótulo dos favoritos",
          env["BAR_Y"] + 26 < env["DOCK_LABEL_Y"],
          f"{env['BAR_Y'] + 26:.0f} < {env['DOCK_LABEL_Y']:.0f}")

    # continuar assistindo
    step = env["WATCH_W"] + env["WATCH_GAP"]
    check("terceiro card cortado na borda direita",
          env["WATCH_X"] + 2 * step + env["WATCH_W"] > W,
          f"{env['WATCH_X'] + 2 * step + env['WATCH_W']:.0f} > {W:.0f}")
    check("segundo card inteiro, indicando rolagem",
          env["WATCH_X"] + step + env["WATCH_W"] <= W,
          f"{env['WATCH_X'] + step + env['WATCH_W']:.0f} <= {W:.0f}")
    check("cards de vídeo não invadem a barra de progresso",
          env["WATCH_Y"] + env["WATCH_H"] + 40 + 2 * 19 < env["BAR_Y"],
          f"{env['WATCH_Y'] + env['WATCH_H'] + 78:.0f} < {env['BAR_Y']:.0f}")
    check("rótulo de 'Continuar assistindo' acima dos cards",
          env["WATCH_LABEL_Y"] < env["WATCH_Y"])

    # rodapé
    check("rótulo dos favoritos acima do painel", env["DOCK_LABEL_Y"] < env["DOCK_Y"])
    check("painel dentro da margem direita", env["DOCK_X"] + env["DOCK_W"] <= W - SAFE + 1)
    check("painel dentro da margem inferior", env["DOCK_Y"] + env["DOCK_H"] <= H - 36,
          f"{env['DOCK_Y'] + env['DOCK_H']:.0f} <= {H - 36:.0f}")
    last = env["CARD_X0"] + 5 * env["CARD_STEP"] + env["CARD_W"]
    check("seis cards simétricos dentro do painel",
          abs((env["CARD_X0"] - env["DOCK_X"]) - (env["DOCK_X"] + env["DOCK_W"] - last)) <= 1.5,
          f"esq {env['CARD_X0'] - env['DOCK_X']:.0f} / dir "
          f"{env['DOCK_X'] + env['DOCK_W'] - last:.0f}")
    check("cards dentro do painel na vertical",
          env["CARD_Y"] >= env["DOCK_Y"] and env["CARD_Y"] + env["CARD_H"] <= env["DOCK_Y"] + env["DOCK_H"])
    check("cards não se sobrepõem",
          env["CARD_STEP"] > env["CARD_W"], f"{env['CARD_STEP']:.0f} > {env['CARD_W']:.0f}")
    check("card em foco (1,055×) continua dentro do painel",
          env["CARD_W"] * 1.055 <= env["CARD_W"] + 2 * (env["CARD_Y"] - env["DOCK_Y"]) + 24,
          "sobra vertical de 13 px para o aumento")

    # grade de aplicativos
    check("seis colunas da grade dentro da margem",
          env["GRID_X"] + 5 * env["GRID_DX"] + env["GRID_W"] <= W - SAFE + 1,
          f"{env['GRID_X'] + 5 * env['GRID_DX'] + env['GRID_W']:.0f} <= {W - SAFE:.0f}")
    check("grade começa abaixo do cabeçalho", env["GRID_Y"] > 150)

    failures = 0
    for label, ok, detail in checks:
        print(("OK   " if ok else "FALHA ") + label + (f"  ({detail})" if detail else ""))
        failures += 0 if ok else 1
    print(f"\n{len(checks) - failures}/{len(checks)} verificações de layout passaram")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
