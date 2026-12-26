#!/usr/bin/env python3
"""Verificação estática leve do código Java do Lume TV (sem SDK Android).

Confere três coisas que o compilador pegaria e que a revisão manual esquece:

1. conflito de contrato: membros de Launcher/Glass usados pelos painéis (v.x);
2. chamadas sem receptor em Launcher.java que não existem na classe nem na base;
3. uso de API do Android acima da API mínima fora de SdkCalls.java.

Uso: python3 tools/check/check.py
"""
import re, sys, pathlib

ROOT = pathlib.Path(__file__).resolve().parents[2]
SRC = ROOT / "app/src/main/java/br/lume/tv"

VIEW_MEMBERS = {
    # métodos herdados de android.view.View / Object usados como v.<x>
    "invalidate", "postInvalidateOnAnimation", "postInvalidateDelayed", "post", "postDelayed",
    "removeCallbacks", "removeCallbacksAndMessages", "setContentDescription", "getResources",
    "requestFocus", "setFocusable", "setFocusableInTouchMode", "setClickable", "setVisibility",
    "getWidth", "getHeight", "isDestroyed", "playSoundEffect", "setKeepScreenOn",
    "getContext", "getParent", "setBackgroundColor", "toString", "hashCode", "equals",
    "onDraw", "onTouchEvent", "onGenericMotionEvent", "onHoverEvent", "dispatchKeyEvent",
    "performClick", "animate", "setTag", "getTag", "bringToFront", "computeScroll",
}

JAVA_API = {
    # java.lang, java.util, java.text triviais usados sem receptor
    "String", "Math", "System", "Integer", "Long", "Float", "Boolean", "Character",
    "Object", "Class", "Exception", "RuntimeException", "Thread", "StringBuilder",
    "super", "this", "return", "new", "if", "for", "while", "switch", "catch", "try",
    "synchronized", "assert", "throw", "else", "do", "case", "default", "instanceof",
    "colorToHSV", "rgb", "red", "green", "blue", "alpha", "HSVToColor",
    "max", "min", "abs", "round", "floor", "ceil", "cos", "sin", "atan2", "sqrt", "pow",
    "exp", "toDegrees", "toRadians", "signum", "currentTimeMillis", "uptimeMillis",
    "elapsedRealtime", "nanoTime", "getProperty", "arraycopy",
    "valueOf", "isLetterOrDigit", "toUpperCase", "substring", "isUpperCase",
    "createScaledBitmap", "createBitmap", "decodeResource", "decodeByteArray", "decodeFile",
}


def declared(java: str) -> tuple:
    """Nomes de métodos e de campos declarados na classe (inclui listas `a, b, c;`)."""
    methods = set(
        re.findall(r"(?:^|\s)(?:public|private|protected|static|final|abstract|\s)*"
                   r"[A-Za-z_][\w<>\[\], .]*\s+(\w+)\s*\(", java, re.M))
    fields = set()
    # qualquer identificador atribuído na classe conta como membro (evita falso negativo)
    fields |= set(re.findall(r"(?<![\w.$])([a-zA-Z_]\w*)\s*(?:\+\+|--|[+\-*/|&]?=(?!=))", java))
    for statement in re.findall(r"(?:^|[;{}])\s*((?:public|private|protected|static|final|"
                                r"volatile|transient|\s)*[A-Za-z_][\w<>\[\], .]*?\s+"
                                r"[\w\s,=()\".<>{}+\-*/%|&?^!:'\[\]]*);", java):
        head = statement.split("=")[0].strip()
        names = head.split()
        if len(names) < 2:
            continue
        tail = " ".join(names[1:])
        for chunk in tail.split(","):
            name = chunk.strip().split("[")[0].split("=")[0].strip()
            if re.fullmatch(r"[A-Za-z_]\w*", name):
                fields.add(name)
    return methods, fields


def main() -> int:
    files = {p.name: p.read_text(encoding="utf-8") for p in sorted(SRC.glob("*.java"))}
    launcher = files["Launcher.java"]
    glass = files["Glass.java"]
    l_methods, l_fields = declared(launcher)
    g_methods, g_fields = declared(glass)
    known_m = l_methods | g_methods | VIEW_MEMBERS
    known_f = l_fields | g_fields

    problems = []

    # 1. contrato dos painéis
    for name in ("ControlCenter.java", "ControlGlass.java", "Store.java", "ControlDeck.java",
                 "Music.java", "HomeActivity.java"):
        text = files[name]
        for member in sorted(set(re.findall(r"(?<![\w.])v\.(\w+)", text))):
            if member in known_m or member in known_f:
                continue
            problems.append(f"{name}: usa v.{member}, que não existe em Launcher/Glass/View")
        for member in sorted(set(re.findall(r"(?<![\w.])view\.(\w+)", text))):
            if member in known_m or member in known_f:
                continue
            problems.append(f"{name}: usa view.{member}, que não existe em Launcher/Glass/View")

    # 2. chamadas sem receptor em Launcher
    calls = set(re.findall(r"(?<![\w.$])([a-zA-Z_]\w*)\s*\(", launcher))
    for name in sorted(calls):
        if name in known_m or name in JAVA_API:
            continue
        if name[0].islower():
            problems.append(f"Launcher.java: chamada '{name}(' sem declaração conhecida")

    # 3. API alta fora de SdkCalls
    # Só o que exige guarda de SDK_INT acima de 21 precisa atravessar SdkCalls.
    upper = {"getNetworkCapabilities", "areAnimatorsEnabled", "canRequestPackageInstalls",
             "RECEIVER_EXPORTED", "requestRebind", "getCurrentInterruptionFilter"}
    for name, text in files.items():
        if name == "SdkCalls.java":
            continue
        for token in sorted(upper):
            if re.search(r"\b" + token + r"\b", text):
                problems.append(f"{name}: usa {token} (conferir API mínima 21)")

    for p in problems:
        print("AVISO " + p)
    print(f"{len(problems)} aviso(s)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
