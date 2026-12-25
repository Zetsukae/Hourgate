"""Draw Hourwood's button sheet: the rings, buttons, arrows, plates and letters
the single-screen interface takes from its 512 x 256 atlas.

Every picture is drawn here; only the places are given, by the rectangles the
interface code reads. Writes the sheet the game loads (custom_ui01.ctxb) and
the same drawing at four times its size (ui_atlas.png).
"""

from __future__ import annotations

import argparse
import math
import struct
from pathlib import Path

from PIL import Image, ImageDraw, ImageFilter, ImageFont

ROOT = Path(__file__).resolve().parents[3]
BOLD = ROOT / "tools/oot3d/ui_menu/font/AlegreyaSans-Bold.ttf"
EMBLEM = ROOT / "tools/triaevum_release/branding/masters/game_icon.png"
OUTPUT = ROOT / "runtime/triaevum_resources/topscreen/hourwood"
S, SHARP = 16, 4  # drawing and shipped pixels per texel
WIDTH, HEIGHT = 512, 256

INK, CREAM = (24, 15, 9), (246, 236, 212)
GOLD, GOLD_LIGHT, GOLD_DARK = (222, 170, 62), (252, 222, 132), (138, 88, 26)
WOOD, WOOD_LIGHT, TAN = (40, 27, 18), (74, 50, 32), (176, 146, 100)

# Letters of the hint line: place, size, offset and advance (x, y, w, h, dy, dx, advance).
LETTERS = {
    "B": (350, 170, 21, 25, 3, -1, 19), "a": (143, 208, 20, 20, 8, -2, 16), "c": (25, 209, 19, 20, 8, -2, 16),
    "k": (149, 180, 20, 25, 3, -2, 15), "C": (77, 124, 22, 26, 2, -2, 19), "l": (374, 197, 11, 25, 3, -2, 9),
    "e": (326, 143, 20, 20, 8, -2, 16), "r": (220, 124, 16, 20, 8, -2, 12), "A": (462, 139, 24, 25, 3, -3, 19),
    "(": (349, 108, 15, 31, 1, -2, 11), "H": (102, 152, 22, 25, 3, -1, 21), "o": (296, 199, 21, 20, 8, -2, 17),
    "d": (486, 167, 20, 25, 3, -2, 17), ")": (367, 108, 15, 31, 1, -3, 11), "V": (300, 143, 23, 25, 3, -3, 19),
    "i": (441, 196, 11, 25, 3, -2, 8), "w": (224, 204, 26, 20, 8, -3, 21), "M": (165, 124, 25, 25, 3, -1, 24),
    "Z": (250, 176, 21, 25, 3, -2, 18), "m": (195, 204, 26, 20, 8, -2, 23), "I": (388, 197, 11, 25, 3, -1, 10),
    "n": (79, 153, 20, 20, 8, -2, 17), "O": (435, 140, 24, 25, 3, -2, 21), "u": (97, 208, 20, 20, 8, -2, 17),
    "t": (320, 46, 16, 24, 4, -3, 11), "P": (296, 171, 21, 25, 3, -1, 18)}


class Piece:
    """One rectangle of the sheet, in texels."""

    def __init__(self, x: float, y: float, width: float, height: float):
        self.at = (round(x * S), round(y * S))
        self.size = (round(width * S), round(height * S))
        self.image = Image.new("RGBA", self.size, (0, 0, 0, 0))

    def mask(self) -> tuple[Image.Image, ImageDraw.ImageDraw]:
        mask = Image.new("L", self.size, 0)
        return mask, ImageDraw.Draw(mask)

    def paint(self, mask: Image.Image, color, top=None) -> None:
        """Fill the shape, shading from `top` to `color` when both are given."""
        layer = Image.new("RGBA", self.size, (*color[:3], 255))
        if top is not None:
            box = mask.getbbox()
            shade = Image.new("L", (1, self.size[1]), 0)
            for row in range(box[1], box[3]):
                shade.putpixel((0, row), round(255 * (1 - (row - box[1]) / max(1, box[3] - box[1]))))
            layer = Image.composite(Image.new("RGBA", self.size, (*top, 255)), layer, shade.resize(self.size))
        if len(color) == 4:
            mask = mask.point(lambda value: value * color[3] // 255)
        layer.putalpha(mask)
        self.image.alpha_composite(layer)

    def inked(self, mask: Image.Image, color, top=None, ink: float = 1.1) -> None:
        self.paint(grow(mask, ink), INK)
        self.paint(mask, color, top)


def grow(mask: Image.Image, texels: float) -> Image.Image:
    radius = texels * S
    return mask.filter(ImageFilter.GaussianBlur(radius / 2)).point(lambda value: min(255, value * 9) if value > 6 else 0)


def scaled(points):
    return [(x * S, y * S) for x, y in points]


def letters(piece: Piece, text: str, size: float, center: tuple[float, float], fit: float | None = None) -> Image.Image:
    font = ImageFont.truetype(str(BOLD), size * S)
    box = font.getbbox(text, anchor="ls")
    mask = Image.new("L", (box[2] - box[0] + 8, box[3] - box[1] + 8), 0)
    ImageDraw.Draw(mask).text((4 - box[0], 4 - box[1]), text, font=font, fill=255, anchor="ls")
    if fit is not None and mask.width > fit * S:
        mask = mask.resize((round(fit * S), mask.height), Image.LANCZOS)
    full = Image.new("L", piece.size, 0)
    full.paste(mask, (round(center[0] * S - mask.width / 2), round(center[1] * S - mask.height / 2)))
    return full


def ring() -> Image.Image:
    piece = Piece(0, 0, 48, 48)
    disc, draw = piece.mask()
    draw.ellipse(scaled([(4, 4), (44, 44)]), fill=255)
    piece.paint(disc, (*WOOD, 120))
    for outer, inner, color, top in ((21.2, 18.0, INK, None), (20.6, 18.8, GOLD_DARK, GOLD_LIGHT)):
        rim, draw = piece.mask()
        draw.ellipse(scaled([(24 - outer, 24 - outer), (24 + outer, 24 + outer)]), fill=255)
        draw.ellipse(scaled([(24 - inner, 24 - inner), (24 + inner, 24 + inner)]), fill=0)
        piece.paint(rim, color, top)
    return piece.image


def button(label: str) -> Image.Image:
    piece = Piece(0, 0, 32, 32)
    for radius, color, top in ((13.2, INK, None), (12.4, GOLD_DARK, GOLD_LIGHT), (10.9, WOOD, WOOD_LIGHT)):
        disc, draw = piece.mask()
        draw.ellipse(scaled([(16 - radius, 16 - radius), (16 + radius, 16 + radius)]), fill=255)
        piece.paint(disc, color, top)
    piece.paint(letters(piece, label, 19 if len(label) == 1 else 14, (16, 16)), CREAM)
    return piece.image


def label(text: str) -> Image.Image:
    piece = Piece(0, 0, 16, 16)
    piece.inked(letters(piece, text, 14 if len(text) == 1 else 11.5, (7.6, 8.5), 13), GOLD, GOLD_LIGHT, 0.9)
    return piece.image


def key(letter: str, left: bool) -> Image.Image:
    """The L and R tab keys, their arrow on the outer side."""
    piece = Piece(0, 0, 37, 28)
    for inset, color, top in ((1.0, INK, None), (1.9, GOLD_DARK, GOLD_LIGHT), (3.1, WOOD, WOOD_LIGHT)):
        plate, draw = piece.mask()
        draw.rounded_rectangle(scaled([(inset, inset), (37 - inset, 28 - inset)]), radius=(5 - inset * 0.7) * S, fill=255)
        piece.paint(plate, color, top)
    piece.paint(letters(piece, letter, 17, (24.25 if left else 13.25, 13.4)), CREAM)
    arrow, draw = piece.mask()
    points = [(7.5, 13.4), (12.5, 9.2), (12.5, 12), (17, 12), (17, 14.8), (12.5, 14.8), (12.5, 17.6)]
    draw.polygon(scaled(points if left else [(37.4 - x, y) for x, y in points]), fill=255)
    piece.paint(arrow, GOLD, GOLD_LIGHT)
    return piece.image


def cross() -> Image.Image:
    piece = Piece(0, 0, 29, 29)
    for grown, color, top in ((0.0, INK, None), (-1.0, GOLD_DARK, GOLD_LIGHT), (-2.2, WOOD, WOOD_LIGHT)):
        shape, draw = piece.mask()
        reach, half = 13.6 + grown, 5.2 + grown
        for x, y in ((reach, half), (half, reach)):
            draw.rounded_rectangle(scaled([(14.5 - x, 14.5 - y), (14.5 + x, 14.5 + y)]), radius=1.6 * S, fill=255)
        piece.paint(shape, color, top)
    return piece.image


def cycle() -> Image.Image:
    """Two arrows that chase each other: this item has more than one choice."""
    piece = Piece(0, 0, 40, 40)
    shape, draw = piece.mask()
    for turn in (0.0, math.pi):
        def at(angle: float, radius: float) -> tuple[float, float]:
            return 20 + math.cos(angle + turn) * radius, 20 + math.sin(angle + turn) * radius
        steps = [math.radians(-165 + step * 5) for step in range(24)]
        width = [1.0 + 1.5 * index / 23 for index in range(24)]  # swells like a brush stroke
        draw.polygon(scaled([at(a, 13 + w) for a, w in zip(steps, width)] +
                            [at(a, 13 - w) for a, w in reversed(list(zip(steps, width)))]), fill=255)
        head = math.radians(-52)
        draw.polygon(scaled([at(head, 18.6), at(head, 7.4), at(head + 0.62, 13)]), fill=255)
    piece.inked(shape, GOLD, GOLD_LIGHT, 1.4)
    return piece.image


def arrow() -> Image.Image:
    piece = Piece(0, 0, 28, 26)
    shape, draw = piece.mask()
    draw.polygon(scaled([(6, 3.5), (23.5, 13), (6, 22.5), (10, 13)]), fill=255)
    piece.inked(shape, GOLD, GOLD_LIGHT, 1.3)
    return piece.image


def panel() -> Image.Image:
    """Drawn in nine parts: only its corners keep their shape."""
    piece = Piece(0, 0, 128, 32)
    for inset, color in ((0.0, INK), (0.8, TAN), (1.9, INK), (2.4, WOOD)):
        shape, draw = piece.mask()
        cut = 3.4 - inset * 0.6
        a, b, c, d = inset, inset, 128 - inset, 32 - inset
        draw.polygon(scaled([(a + cut, b), (c - cut, b), (c, b + cut), (c, d - cut), (c - cut, d), (a + cut, d), (a, d - cut),
                             (a, b + cut)]), fill=255)
        piece.paint(shape, color)
    return piece.image


def eye() -> Image.Image:
    piece = Piece(0, 0, 48, 32)
    shape, draw = piece.mask()
    upper = [(4 + 40 * t / 40, 17 - 11.5 * math.sin(math.pi * t / 40) ** 0.8) for t in range(41)]
    lower = [(44 - 40 * t / 40, 17 + 9.5 * math.sin(math.pi * t / 40) ** 0.9) for t in range(41)]
    draw.polygon(scaled(upper + lower), fill=255)
    piece.inked(shape, (214, 196, 158), CREAM, 1.7)
    for radius, color, top in ((8.4, INK, None), (7.2, (18, 108, 80), (96, 206, 146)), (3.4, INK, None)):
        iris, draw = piece.mask()
        draw.ellipse(scaled([(24 - radius, 16 - radius), (24 + radius, 16 + radius)]), fill=255)
        piece.paint(Image.composite(iris, Image.new("L", piece.size, 0), shape), color, top)
    glint, draw = piece.mask()
    draw.ellipse(scaled([(26, 10.5), (29.4, 13.9)]), fill=255)
    piece.paint(glint, CREAM)
    return piece.image


def camera() -> Image.Image:
    piece = Piece(0, 0, 36, 21)
    shape, draw = piece.mask()
    draw.rounded_rectangle(scaled([(3, 3), (23, 18)]), radius=2.6 * S, fill=255)
    draw.polygon(scaled([(24.5, 10.5), (32.5, 4), (32.5, 17)]), fill=255)
    piece.inked(shape, GOLD_DARK, GOLD_LIGHT, 1.3)
    window, draw = piece.mask()
    draw.rounded_rectangle(scaled([(6, 6), (20, 15)]), radius=1.2 * S, fill=255)
    piece.paint(window, WOOD, WOOD_LIGHT)
    return piece.image


def question() -> Image.Image:
    piece = Piece(0, 0, 16, 16)
    for radius, color, top in ((7.6, INK, None), (6.9, GOLD_DARK, GOLD_LIGHT), (5.8, WOOD, WOOD_LIGHT)):
        disc, draw = piece.mask()
        draw.ellipse(scaled([(8 - radius, 8 - radius), (8 + radius, 8 + radius)]), fill=255)
        piece.paint(disc, color, top)
    piece.paint(letters(piece, "?", 11, (8, 8)), CREAM)
    return piece.image


def word(text: str) -> Image.Image:
    piece = Piece(0, 0, 64, 16)
    mask = letters(piece, text, 17.5, (32.5, 9), 59)
    piece.inked(mask, GOLD, GOLD_LIGHT, 1.0)
    return piece.image


def draw_sheet() -> Image.Image:
    sheet = Image.new("RGBA", (WIDTH * S, HEIGHT * S), (0, 0, 0, 0))

    def put(image: Image.Image, x: float, y: float) -> None:
        sheet.paste(image, (round(x * S), round(y * S)))

    for x in (46 + 51, 148):
        put(ring(), x, 3)
    firefly = Image.open(EMBLEM).convert("RGBA").resize((46 * S, 46 * S), Image.LANCZOS)
    put(firefly, 200, 4)
    for text, x in (("A", 46), ("B", 81), ("X", 116), ("Y", 151), ("ZL", 186)):
        put(button(text), x, 89)
    for text, x, y in (("X", 207, 227), ("Y", 226, 227), ("B", 363, 225), ("ZL", 188, 227), ("ZR", 47, 231), ("ZL", 245, 227)):
        put(label(text), x, y)
    put(cycle(), 320, 3)
    put(panel(), 375, 38)
    put(arrow(), 46, 124)
    put(cross(), 385, 108)
    put(key("L", True), 462, 108)
    put(key("R", False), 240, 117)
    put(eye(), 451, 73)
    put(camera(), 320, 198)
    put(word("SELECT"), 277, 222)
    put(question(), 344, 222)
    # The shade behind an open picker, and the plain bar the hold ring is cut from.
    put(Image.new("RGBA", (20 * S, 20 * S), (12, 8, 5, 178)), 400, 195)
    put(Image.new("RGBA", (9 * S, 7 * S), (255, 255, 255, 255)), 421, 188)
    for character, (x, y, width, height, down, across, advance) in LETTERS.items():
        piece = Piece(x, y, width, height)
        font = ImageFont.truetype(str(BOLD), 29 * S)
        natural = font.getlength(character)
        room = advance * S
        stretch = max(0.8, min(1.12, room / natural))
        mask = Image.new("L", (round(natural) + 8 * S, height * S), 0)
        ImageDraw.Draw(mask).text((4 * S, (25.6 - down) * S), character, font=font, fill=255, anchor="ls")
        mask = mask.resize((round(mask.width * stretch), mask.height), Image.LANCZOS)
        full, _ = piece.mask()
        full.paste(mask, (round((-across - 4 * stretch) * S + (room - natural * stretch) / 2), 0))
        piece.inked(full, CREAM, None, 1.2)
        put(piece.image, x, y)
    return sheet


def tiled(image: Image.Image) -> bytes:
    """RGBA8 in 8 x 8 blocks of interleaved texels, bytes reversed (A B G R)."""
    pixels, data = image.tobytes(), bytearray()
    order = [(sum(((i >> (2 * bit)) & 1) << bit for bit in range(3)), sum(((i >> (2 * bit + 1)) & 1) << bit for bit in range(3)))
             for i in range(64)]
    for top in range(0, image.height, 8):
        for left in range(0, image.width, 8):
            for x, y in order:
                at = ((top + y) * image.width + left + x) * 4
                data += pixels[at:at + 4][::-1]
    return bytes(data)


def ctxb(image: Image.Image) -> bytes:
    payload = tiled(image)
    header = bytearray(0x48)
    struct.pack_into("<4s5I", header, 0, b"ctxb", 0x48 + len(payload), 1, 0, 0x18, 0x48)
    struct.pack_into("<4s2I", header, 0x18, b"tex ", 0x30, 1)
    struct.pack_into("<IHHHHHHI16s", header, 0x24, len(payload), 1, 0, image.width, image.height, 0x6752, 0x1401, 0, b"hourwood_ui")
    return bytes(header) + payload


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, default=OUTPUT)
    output = parser.parse_args().output
    sheet = draw_sheet()
    # Averaged with its opacity, so that no dark fringe appears round a shape.
    sheet.convert("RGBa").resize((WIDTH * SHARP, HEIGHT * SHARP), Image.BOX).convert("RGBA").save(output / "ui_atlas.png", optimize=True)
    (output / "custom_ui01.ctxb").write_bytes(ctxb(sheet.convert("RGBa").resize((WIDTH, HEIGHT), Image.BOX).convert("RGBA")))


if __name__ == "__main__":
    main()
