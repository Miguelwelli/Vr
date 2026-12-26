"""Normaliza o bit de sobreposição reservado em leitores TrueType antigos.
As curvas e métricas permanecem iguais. Basta executar ao trocar as fontes.
Requer fontTools. A licença OFL das fontes acompanha os arquivos TTF.
"""
from pathlib import Path
from fontTools.ttLib import TTFont

for path in (Path(__file__).resolve().parents[2] / "app/src/main/assets/lume-musica/media").glob("DMSans*.ttf"):
    font = TTFont(path, recalcTimestamp=False)
    glyphs = font["glyf"]
    for key in font.getGlyphOrder():
        glyph = glyphs[key]
        if glyph.isComposite():
            for part in glyph.components:
                part.flags &= ~0x400
        elif glyph.numberOfContours > 0:
            for i in range(len(glyph.flags)):
                glyph.flags[i] &= ~0x40
    font.save(path)
