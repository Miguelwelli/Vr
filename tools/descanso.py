#!/usr/bin/env python3
"""Gera as 4 paisagens originais do descanso do LumeTV (sem assets de terceiros).
Uso: python3 tools/descanso.py  -> app/src/main/res/drawable-nodpi/descanso0..3.webp
"""
import math, os, random
from PIL import Image, ImageDraw, ImageFilter

W, H = 1440, 810
OUT = os.path.join(os.path.dirname(__file__), "..", "app/src/main/res/drawable-nodpi")

def lerp(a, b, t): return tuple(int(a[i] + (b[i] - a[i]) * t) for i in range(3))

def vgrad(stops):
    img = Image.new("RGB", (1, H))
    px = img.load()
    for y in range(H):
        t = y / (H - 1)
        for (t0, c0), (t1, c1) in zip(stops, stops[1:]):
            if t0 <= t <= t1:
                px[0, y] = lerp(c0, c1, (t - t0) / max(1e-6, t1 - t0)); break
        else:
            px[0, y] = stops[-1][1]
    return img.resize((W, H))

def glow(img, cx, cy, r, color, strength=1.0):
    layer = Image.new("L", (W, H), 0)
    d = ImageDraw.Draw(layer)
    d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=int(255 * strength))
    layer = layer.filter(ImageFilter.GaussianBlur(r * 0.55))
    solid = Image.new("RGB", (W, H), color)
    img.paste(solid, (0, 0), layer.point(lambda v: int(v * 0.85)))
    return img

def ridge(seed, base, amp, rough=0.5):
    rnd = random.Random(seed)
    pts, y = [], base
    step = 90
    vals = [base + rnd.uniform(-amp, amp) for _ in range(W // step + 3)]
    for x in range(0, W + 1, 6):
        i = x / step; i0 = int(i); f = i - i0
        f = f * f * (3 - 2 * f)
        y = vals[i0] * (1 - f) + vals[min(i0 + 1, len(vals) - 1)] * f
        y += math.sin(x * 0.011 + seed) * amp * 0.18 * rough
        pts.append((x, y))
    return pts

def mountains(img, seed, base, amp, color, snow=None):
    pts = ridge(seed, base, amp)
    layer = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    d = ImageDraw.Draw(layer)
    d.polygon(pts + [(W, H), (0, H)], fill=color + (255,))
    if snow:
        for x, y in pts[::14]:
            if y < base - amp * 0.35:
                d.polygon([(x - 26, y + 30), (x, y - 2), (x + 26, y + 30), (x + 8, y + 20), (x, y + 27), (x - 10, y + 19)], fill=snow + (235,))
    img.paste(layer, (0, 0), layer)
    return pts

def stars(img, seed, n=260, ymax=0.62):
    rnd = random.Random(seed)
    d = ImageDraw.Draw(img, "RGBA")
    for _ in range(n):
        x, y = rnd.uniform(0, W), rnd.uniform(0, H * ymax)
        r = rnd.uniform(0.6, 2.0); a = int(rnd.uniform(60, 235) * (1 - y / (H * ymax) * 0.55))
        d.ellipse([x - r, y - r, x + r, y + r], fill=(255, 255, 255, a))

def water(img, top, c_top, c_bot, reflect=None, seed=7):
    band = vgrad([(0, c_top), (1, c_bot)]).crop((0, 0, W, H - top))
    img.paste(band, (0, top))
    rnd = random.Random(seed)
    d = ImageDraw.Draw(img, "RGBA")
    if reflect:
        cx, col = reflect
        for i in range(90):
            y = top + 8 + (i / 90) ** 1.6 * (H - top - 30)
            wdt = 30 + i * 2.6 + rnd.uniform(-14, 14)
            a = int(120 * (1 - i / 95))
            d.line([cx - wdt / 2 + rnd.uniform(-8, 8), y, cx + wdt / 2 + rnd.uniform(-8, 8), y], fill=col + (a,), width=3)
    for _ in range(140):
        x, y = rnd.uniform(0, W), rnd.uniform(top + 6, H - 8)
        ln = rnd.uniform(14, 70)
        d.line([x, y, x + ln, y], fill=(255, 255, 255, rnd.randint(14, 46)), width=2)

def trees(img, seed, base, color, n=90, hmax=120):
    rnd = random.Random(seed)
    d = ImageDraw.Draw(img, "RGBA")
    for _ in range(n):
        x = rnd.uniform(-20, W + 20); h = rnd.uniform(hmax * 0.45, hmax)
        y = base + rnd.uniform(0, 60) + (hmax - h) * 0.25
        w = h * 0.34
        for k in range(3):
            yy = y - h * (0.32 * k); ww = w * (1 - k * 0.26)
            d.polygon([(x - ww / 2, yy), (x + ww / 2, yy), (x, yy - h * 0.42)], fill=color + (255,))
        d.rectangle([x - 3, y - 4, x + 3, y + 12], fill=color + (255,))

def vignette(img, strength=0.34):
    mask = Image.new("L", (W, H), 0)
    d = ImageDraw.Draw(mask)
    d.ellipse([-W * 0.28, -H * 0.34, W * 1.28, H * 1.34], fill=255)
    mask = mask.filter(ImageFilter.GaussianBlur(190))
    dark = Image.new("RGB", (W, H), (2, 6, 18))
    img.paste(dark, (0, 0), mask.point(lambda v: int((255 - v) * strength)))
    return img

def finish(img, name):
    img = vignette(img).filter(ImageFilter.GaussianBlur(0.6))
    path = os.path.join(OUT, name)
    img.save(path, "WEBP", quality=82, method=6)
    print(name, os.path.getsize(path))

# 0 — Aurora sobre montanhas e lago
img = vgrad([(0, (4, 10, 38)), (0.45, (10, 34, 78)), (0.72, (16, 74, 96)), (1, (8, 30, 54))])
stars(img, 11, 340)
for band, (col, base, amp, a) in enumerate([((46, 255, 176), 210, 90, 120), ((70, 200, 255), 150, 120, 80), ((150, 110, 255), 110, 90, 55)]):
    layer = Image.new("RGBA", (W, H), (0, 0, 0, 0)); d = ImageDraw.Draw(layer)
    for x in range(0, W, 4):
        y = base + math.sin(x * 0.0035 + band * 1.7) * amp + math.sin(x * 0.011 + band) * 22
        d.line([x, y, x, y + 210], fill=col + (a,), width=4)
    img.paste(layer.filter(ImageFilter.GaussianBlur(26)), (0, 0), layer.filter(ImageFilter.GaussianBlur(26)))
img = glow(img, 1180, 130, 90, (220, 235, 255), 0.5)
d = ImageDraw.Draw(img); d.ellipse([1146, 96, 1214, 164], fill=(238, 244, 255))
mountains(img, 21, 520, 130, (18, 42, 74), snow=(214, 232, 248))
mountains(img, 22, 600, 90, (10, 28, 52), snow=(190, 214, 238))
water(img, 648, (14, 58, 84), (5, 20, 42), reflect=(1180, (190, 220, 255)), seed=23)
trees(img, 24, 664, (4, 16, 30), 70, 105)
finish(img, "descanso0.webp")

# 1 — Pôr do sol no deserto
img = vgrad([(0, (46, 26, 84)), (0.38, (148, 54, 96)), (0.62, (238, 110, 74)), (0.78, (252, 176, 92)), (1, (120, 62, 58))])
img = glow(img, 720, 560, 330, (255, 196, 110), 0.95)
d = ImageDraw.Draw(img); d.ellipse([636, 476, 804, 644], fill=(255, 224, 160))
mountains(img, 31, 560, 55, (122, 58, 78))
for seed, base, amp, col in [(32, 630, 46, (150, 72, 66)), (33, 700, 52, (104, 48, 54)), (34, 772, 40, (66, 32, 44))]:
    pts = ridge(seed, base, amp)
    layer = Image.new("RGBA", (W, H), (0, 0, 0, 0)); dd = ImageDraw.Draw(layer)
    dd.polygon(pts + [(W, H), (0, H)], fill=col + (255,))
    dd.line(pts, fill=(255, 205, 150, 150), width=3)
    img.paste(layer, (0, 0), layer)
finish(img, "descanso1.webp")

# 2 — Amanhecer no oceano
img = vgrad([(0, (24, 52, 112)), (0.4, (72, 120, 178)), (0.64, (168, 196, 222)), (0.76, (250, 206, 158)), (1, (90, 120, 150))])
stars(img, 41, 90, 0.3)
img = glow(img, 1010, 585, 300, (255, 214, 150), 0.9)
d = ImageDraw.Draw(img); d.ellipse([946, 521, 1074, 649], fill=(255, 238, 196))
mountains(img, 42, 585, 80, (44, 74, 110))
water(img, 612, (96, 150, 186), (26, 70, 116), reflect=(1010, (255, 224, 170)), seed=43)
mountains(img, 44, 760, 46, (16, 36, 62))
finish(img, "descanso2.webp")

# 3 — Vale roxo sob a lua
img = vgrad([(0, (10, 8, 40)), (0.45, (38, 26, 88)), (0.72, (84, 52, 128)), (1, (30, 24, 66))])
stars(img, 51, 380)
img = glow(img, 300, 150, 120, (226, 222, 255), 0.65)
d = ImageDraw.Draw(img); d.ellipse([256, 106, 344, 194], fill=(242, 240, 255))
d.ellipse([282, 92, 362, 182], fill=(24, 18, 66))
mountains(img, 52, 500, 140, (52, 40, 104), snow=(226, 218, 248))
mountains(img, 53, 592, 95, (34, 26, 76), snow=(205, 196, 238))
water(img, 660, (58, 48, 118), (18, 16, 52), reflect=(300, (216, 210, 255)), seed=54)
trees(img, 55, 676, (12, 10, 38), 85, 115)
finish(img, "descanso3.webp")
