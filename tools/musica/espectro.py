"""Extrai 68 níveis de energia das seis faixas fornecidas, sem regravar o áudio.
Só é preciso executar após trocar os MP3. Requer Python 3, NumPy e FFmpeg.
"""
import base64
import json
import subprocess
from pathlib import Path

import numpy as np

assets = Path(__file__).resolve().parents[2] / "app/src/main/assets/lume-musica"
rate, size, fps = 24000, 2048, 20
window = np.hanning(size)
cuts = np.rint(np.geomspace(3, 980, 69)).astype(int)
result = []
for idx in range(6):
    src = assets / "media" / f"faixa{idx}.mp3"
    raw = subprocess.check_output(["ffmpeg", "-loglevel", "error", "-i", str(src),
                                   "-ac", "1", "-ar", str(rate), "-f", "f32le", "-"])
    signal = np.pad(np.frombuffer(raw, dtype="<f4"), size // 2)
    frames = np.lib.stride_tricks.sliding_window_view(signal, size)[::rate // fps]
    fft = np.abs(np.fft.rfft(frames * window, axis=1)) / (size / 4)
    energies = np.stack([fft[:, a:max(a + 1, b)].max(axis=1)
                         for a, b in zip(cuts, cuts[1:])], axis=1)
    db = 20 * np.log10(np.maximum(energies, 1e-6))
    level = np.clip((db + 71 + np.linspace(0, 12, 68)) / 63, 0, 1) ** 1.6
    for n in range(1, len(level)):
        level[n] = np.maximum(level[n], level[n-1] * 0.83)
    data = np.rint(255 * level).astype(np.uint8).tobytes()
    result.append(base64.b64encode(data).decode("ascii"))
(assets / "espectro.js").write_text("// Gerado por tools/musica/espectro.py\nwindow.lumeBands=" +
                                    json.dumps(result, separators=(",", ":")) + ";\n", encoding="utf8")
