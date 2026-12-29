#!/usr/bin/env python3
"""Gera ícone (mipmaps) e banner (launcher de TV) do Arena TV com Pillow.

Uso:  python3 scripts/gerar-icones.py
Saída:
  android-tv/app/src/main/res/mipmap-{mdpi,hdpi,xhdpi,xxhdpi,xxxhdpi}/ic_launcher.png
  android-tv/app/src/main/res/drawable-nodpi/banner.png   (320x180, tamanho do banner de TV)
"""
import os

from PIL import Image, ImageDraw, ImageFont

BASE = os.path.join(os.path.dirname(__file__), "..", "android-tv", "app", "src", "main", "res")
FONT_BOLD = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"

NAVY = (11, 16, 32)
CYAN = (34, 211, 238)
VIOLET = (139, 92, 246)
WHITE = (255, 255, 255)


def gradient(w, h):
    """Gradiente diagonal navy -> violet/navy com brilho cyan no canto."""
    img = Image.new("RGB", (w, h))
    px = img.load()
    for y in range(h):
        for x in range(w):
            t = (x / max(w - 1, 1) + y / max(h - 1, 1)) / 2
            r = int(NAVY[0] + (36 - NAVY[0]) * t)
            g = int(NAVY[1] + (24 - NAVY[1]) * t)
            b = int(NAVY[2] + (70 - NAVY[2]) * t)
            # brilho cyan suave no canto superior direito
            d = ((x - w) ** 2 + y ** 2) ** 0.5 / max(w, h)
            glow = max(0.0, 1 - d * 1.6) * 0.35
            r = int(r + (CYAN[0] - r) * glow)
            g = int(g + (CYAN[1] - g) * glow)
            b = int(b + (CYAN[2] - b) * glow)
            px[x, y] = (r, g, b)
    return img


def play_triangle(draw, cx, cy, s, fill):
    draw.polygon([(cx - s * 0.42, cy - s * 0.62),
                  (cx - s * 0.42, cy + s * 0.62),
                  (cx + s * 0.62, cy)], fill=fill)


def make_icon(size):
    img = gradient(size, size)
    d = ImageDraw.Draw(img, "RGBA")
    # "TV": retângulo arredondado + play no meio + base
    m = size * 0.16
    d.rounded_rectangle([m, size * 0.20, size - m, size * 0.72],
                        radius=size * 0.08, outline=CYAN, width=max(2, size // 24))
    play_triangle(d, size / 2, size * 0.46, size * 0.34, WHITE)
    d.rounded_rectangle([size * 0.34, size * 0.80, size * 0.66, size * 0.87],
                        radius=size * 0.03, fill=VIOLET)
    return img


def make_banner():
    w, h = 320, 180
    img = gradient(w, h)
    d = ImageDraw.Draw(img, "RGBA")
    # TV à esquerda
    d.rounded_rectangle([18, 38, 118, 128], radius=12, outline=CYAN, width=7)
    play_triangle(d, 68, 83, 46, WHITE)
    d.rounded_rectangle([52, 140, 84, 150], radius=4, fill=VIOLET)
    # Texto
    try:
        f_big = ImageFont.truetype(FONT_BOLD, 33)
        f_small = ImageFont.truetype(FONT_BOLD, 16)
    except Exception:
        f_big = f_small = ImageFont.load_default()
    d.text((134, 56), "Arena TV", font=f_big, fill=WHITE)
    d.text((136, 102), "painel do agente", font=f_small, fill=CYAN)
    return img


def main():
    densities = {"mdpi": 48, "hdpi": 72, "xhdpi": 96, "xxhdpi": 144, "xxxhdpi": 192}
    for name, size in densities.items():
        out_dir = os.path.join(BASE, f"mipmap-{name}")
        os.makedirs(out_dir, exist_ok=True)
        make_icon(size).save(os.path.join(out_dir, "ic_launcher.png"))
        print("ícone", name, size)
    out_dir = os.path.join(BASE, "drawable-nodpi")
    os.makedirs(out_dir, exist_ok=True)
    make_banner().save(os.path.join(out_dir, "banner.png"))
    print("banner 320x180")


if __name__ == "__main__":
    main()
