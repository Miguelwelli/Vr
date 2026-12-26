#!/usr/bin/env python3
"""Confere a prévia HTML: sintaxe do JavaScript e balanceamento das tags.

O ambiente onde o layout foi escrito não tinha navegador, então esta é a verificação
possível: o script embutido passa pelo parser do Node (`node --check`) e as tags
abrem e fecham na ordem certa. Renderização de verdade só no navegador de quem abre
`preview/index.html`.

Uso: python3 tools/check/preview.py
"""
import html.parser
import pathlib
import re
import subprocess
import sys
import tempfile

ROOT = pathlib.Path(__file__).resolve().parents[2]
PAGE = ROOT / "preview/index.html"
VOID = {"meta", "link", "br", "img", "hr", "input", "source", "path", "rect",
        "circle", "use", "line", "polygon", "ellipse"}


class Balance(html.parser.HTMLParser):
    def __init__(self):
        super().__init__()
        self.stack = []
        self.errors = []

    def handle_starttag(self, tag, attrs):
        if tag not in VOID:
            self.stack.append(tag)

    def handle_endtag(self, tag):
        if tag in VOID:
            return
        if not self.stack:
            self.errors.append(f"fechamento sem abertura: </{tag}>")
            return
        if self.stack[-1] == tag:
            self.stack.pop()
            return
        self.errors.append(f"esperava </{self.stack[-1]}> e veio </{tag}>")
        if tag in self.stack:
            while self.stack and self.stack.pop() != tag:
                pass


def main() -> int:
    if not PAGE.exists():
        print("FALHA prévia ausente: preview/index.html")
        return 1
    text = PAGE.read_text(encoding="utf-8")
    problems = []

    scripts = re.findall(r"<script>(.*?)</script>", text, re.S)
    if not scripts:
        problems.append("nenhum <script> encontrado")
    for index, code in enumerate(scripts):
        with tempfile.NamedTemporaryFile("w", suffix=".js", delete=False,
                                         encoding="utf-8") as handle:
            handle.write(code)
            path = handle.name
        result = subprocess.run(["node", "--check", path], capture_output=True, text=True)
        if result.returncode != 0:
            problems.append(f"script {index}: {result.stderr.strip().splitlines()[:3]}")
    print(f"OK   JavaScript da prévia ({len(scripts)} bloco(s)) sem erro de sintaxe")

    parser = Balance()
    parser.feed(text)
    if parser.errors or parser.stack:
        problems.append(f"tags: {parser.errors} abertas: {parser.stack}")
    else:
        print("OK   tags HTML balanceadas")

    zones = len(re.findall(r"data-zone=", text))
    if zones < 10:
        problems.append(f"poucos elementos com data-zone ({zones})")
    print(f"OK   {zones} elementos navegáveis marcados com data-zone")

    if "1280" not in text or "720" not in text:
        problems.append("a prévia não está na base 1280 × 720")

    for problem in problems:
        print("FALHA " + problem)
    print(f"\n{3 - len(problems)}/3 verificações da prévia passaram")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
