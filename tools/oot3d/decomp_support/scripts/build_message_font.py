"""Draw Hourwood's HD message font (ltn16.qbf) from Alegreya Sans.

The file holds only letter coverage: the game's own metrics stay in charge
(prepare_qbf_font_pack.py). It replaces the SingleScreen 3.1 font TriAevum
ships, whose permission does not extend to other projects.
"""

from __future__ import annotations

import argparse
import struct
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

CELL = 64
SIZE = 62.4  # of a native cell of 16: 15.6
BASELINE = 52
FALLBACK = ord("*")
CODES = [*range(0x20, 0x7F), *range(0xA0, 0x100), 0x152, 0x153, 0x178, 0x2014, 0x201C, 0x201E, 0x20AC, 0x25C6]
FONT = Path(__file__).resolve().parents[2] / "ui_menu/font/AlegreyaSans-Medium.ttf"


def draw(font: ImageFont.FreeTypeFont, code: int) -> tuple[Image.Image, int, int]:
    """The letter in the middle of its cell, with its left edge and width."""
    glyph = Image.new("L", (CELL, CELL), 0)
    if code == 0x25C6:  # the diamond, which the typeface does not have
        ImageDraw.Draw(glyph).polygon([(32, 16), (46, 34), (32, 52), (18, 34)], fill=255)
        return glyph, 18, 28
    advance = font.getlength(chr(code))
    left = max(0.0, (CELL - advance) / 2)
    ImageDraw.Draw(glyph).text((left, BASELINE), chr(code), font=font, fill=255, anchor="ls")
    return glyph, round(left), round(min(advance, CELL))


def build(font_path: Path = FONT) -> bytes:
    font = ImageFont.truetype(str(font_path), SIZE)
    directory, bitmaps = bytearray(), bytearray()
    for index, code in enumerate(CODES):
        glyph, left, width = draw(font, code)
        directory += struct.pack("<HH4B", code, index, left // 4, max(1, -(-width // 4)), 0, 0)
        levels = [(value * 15 + 127) // 255 for value in glyph.tobytes()]
        bitmaps += bytes(levels[i] << 4 | levels[i + 1] for i in range(0, len(levels), 2))
    header = struct.pack("<4sHHHH4B", b"QBF1", len(CODES), len(CODES), FALLBACK, 0, 4, CELL, CELL, 2)
    return header + bytes(directory) + bytes(bitmaps)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    parser.parse_args().output.write_bytes(build())
