"""paint_menu_art.py [--preview DIR]: paints the menus' own art and writes it
as C++ bytes: ../oot3d_menu_page_data.cpp and the places of its parts,
../oot3d_menu_page_layout.h.

Carved wood, torn paper, scrollwork and the shape of every slot of the pause
menu are drawn here from curves and noise; nothing is taken from any game.
Pages are 2560 x 1440 texels, a picture 1920 x 1080 dp large. Colour is stored
as JPEG, coverage as grey PNG. Needs numpy and Pillow.
"""
import argparse
import io
import math
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

W, H = 2560, 1440
HERE = Path(__file__).resolve().parent
rng = np.random.default_rng(7)


def noise(w, h, cells, octaves=5):
    out, amplitude, total = np.zeros((h, w), "f4"), 1.0, 0.0
    for octave in range(octaves):
        n = cells * 2 ** octave
        grid = rng.random((max(2, int(n * h / w)) + 2, n + 2)).astype("f4")
        out += amplitude * np.asarray(Image.fromarray(grid).resize((w, h), Image.BICUBIC))
        total += amplitude
        amplitude *= 0.55
    return out / total


def smooth(a, b, v):
    t = np.clip((v - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def blur(a, r):
    return np.asarray(Image.fromarray((np.clip(a, 0, 1) * 255).astype("u1")).filter(ImageFilter.GaussianBlur(r)), "f4") / 255


class Layer:
    """Coverage drawn at twice the size of a window of the page."""

    def __init__(self, w=W, h=H, x=0, y=0):
        self.w, self.h, self.x, self.y = w, h, x, y
        self.image = Image.new("L", (w * 2, h * 2))
        self.pen = ImageDraw.Draw(self.image)

    def polygon(self, points):
        self.pen.polygon([((x - self.x) * 2, (y - self.y) * 2) for x, y in points], fill=255)

    def stroke(self, points):
        for (x, y, w), (x1, y1, w1) in zip(points, points[1:]):
            steps = max(1, int(math.hypot(x1 - x, y1 - y)))
            for i in range(steps):
                t = i / steps
                r = (w + (w1 - w) * t) / 2
                cx, cy = x + (x1 - x) * t - self.x, y + (y1 - y) * t - self.y
                self.pen.ellipse(((cx - r) * 2, (cy - r) * 2, (cx + r) * 2, (cy + r) * 2), fill=255)

    def done(self):
        return np.asarray(self.image.resize((self.w, self.h), Image.LANCZOS), "f4") / 255


def spiral(cx, cy, r, start, turn, w, turns=1.55, knob=1.5):
    out = []
    for k in range(110):
        t = k / 109
        a = start + turn * t * turns * 2 * math.pi
        q = r * (1 - t) ** 0.8 + 2
        out.append((cx + math.cos(a) * q, cy + math.sin(a) * q, w * (1.05 - 0.4 * t)))
    x, y, _ = out[-1]
    return out + [(x - 0.5, y, w * knob), (x + 0.5, y, w * knob)]


def vine(layer, x0, y0, x1, y1, amp, step, w):
    """Scrollwork: a stem that swings from curl to curl, each bend filled by one spiral and a leaf."""
    length = math.hypot(x1 - x0, y1 - y0)
    ux, uy = (x1 - x0) / length, (y1 - y0) / length
    count = max(1, round(length / step))
    step = length / count

    def at(s, o):
        return (x0 + ux * s - uy * o, y0 + uy * s + ux * o)

    for i in range(count):
        side, s0 = (1 if i % 2 else -1), i * step
        layer.stroke([(*at(s0 + step * t, -side * amp * math.sin(math.pi * t)), w * (0.75 + 0.5 * math.sin(math.pi * t)))
                      for t in np.linspace(0, 1, 40)])
        cx, cy = at(s0 + step * 0.52, side * amp * 0.12)
        layer.stroke(spiral(cx, cy, amp * 0.92, math.atan2(uy, ux) + side * (math.pi * 0.5 - 0.9), side, w))
        layer.stroke([(*at(s0, 0), w * 0.6), (*at(s0 + step * 0.05, side * amp * 0.4), w * 1.5), (*at(s0 + step * 0.16, side * amp * 0.75), 1.5)])


def grown(points, by):
    area = sum(a[0] * b[1] - b[0] * a[1] for a, b in zip(points, points[1:] + points[:1]))
    s, out = (1 if area > 0 else -1), []

    def normal(a, b):
        length = math.hypot(b[0] - a[0], b[1] - a[1])
        return ((b[1] - a[1]) / length * s, -(b[0] - a[0]) / length * s)

    for i, q in enumerate(points):
        n1, n2 = normal(points[i - 1], q), normal(q, points[(i + 1) % len(points)])
        k = max(1 + n1[0] * n2[0] + n1[1] * n2[1], 0.45)
        out.append((q[0] + (n1[0] + n2[0]) / k * by, q[1] + (n1[1] + n2[1]) / k * by))
    return out


def bounds(points, margin=0):
    xs, ys = [p[0] for p in points], [p[1] for p in points]
    return (math.floor(min(xs)) - margin, math.floor(min(ys)) - margin, math.ceil(max(xs)) + margin, math.ceil(max(ys)) + margin)


# Fine enough to break up the steps between the darkest tones.
GRIT = rng.normal(0, 1.1, (H, W)).astype("f4")
GRAIN, FIBRE, COARSE, PAPER = noise(W, H, 40, 4), noise(W, H, 60, 3), noise(W, H, 5, 6), noise(W, H, 9, 6)


def over(image, color, mask):
    m = mask[..., None]
    return image * (1 - m) + np.asarray(color, "f4") * m


def wood(carving):
    """Dark wood with `carving` cut into it, lit from the top left."""
    height = blur(carving, 1.6) * 0.75 + blur(carving, 5) * 0.5
    gy, gx = np.gradient(height)
    v = 0.62 + 0.6 * (COARSE - 0.5) + (FIBRE - 0.5) * 0.16
    v = v * (1 - 0.16 * blur(carving, 2)) - (gx + gy) * 2.2
    return np.array((58, 41, 27), "f4") * np.clip(v, 0.1, 2.2)[..., None] * 1.42


def slot(image, points, gold=False):
    """A recess of the given shape; gold for what is worn or held."""
    x0, y0, x1, y1 = bounds(points, 40)
    x0, y0, x1, y1 = max(x0, 0), max(y0, 0), min(x1, W), min(y1, H)
    window = (slice(y0, y1), slice(x0, x1))

    def cover(by):
        layer = Layer(x1 - x0, y1 - y0, x0, y0)
        layer.polygon(grown(points, by) if by else points)
        return layer.done()

    full, inner, rim = cover(0), cover(-5), cover(4)
    a = image[window] * (1 - 0.5 * np.clip(blur(rim, 7) - rim, 0, 1))[..., None]
    a = over(over(a, (33, 23, 16), rim), (205, 160, 66) if gold else (92, 69, 46), full)
    top, _, bottom = bounds(points)[1], 0, bounds(points)[3]
    t = np.clip((np.arange(y0, y1)[:, None] - top) / (bottom - top), 0, 1)
    grain = GRAIN[window][..., None]
    if gold:
        c = np.stack([176 - 52 * t, 130 - 46 * t, 42 - 22 * t], -1) * (0.8 + 0.45 * grain)
    else:
        c = np.stack([30 - 6 * t, 22 - 5 * t, 16 - 4 * t], -1) * (0.75 + 0.5 * grain)
    image[window] = over(a, c * (1 - 0.45 * np.clip(1 - blur(inner, 9), 0, 1))[..., None], inner)


RING = 28  # texels a cursor reaches beyond its slot


def ring(points):
    """The white frame round a shape with its glow: above 0.8 the frame, below it the glow."""
    x0, y0, x1, y1 = bounds(points, RING)

    def cover(by):
        layer = Layer(x1 - x0, y1 - y0, x0, y0)
        layer.polygon(grown(points, by))
        return layer.done()

    frame = np.clip(cover(11) - cover(4), 0, 1)
    glow = np.clip(blur(frame, 9) * 1.5, 0, 0.8)
    fade = np.minimum(np.minimum(np.arange(x1 - x0)[None], np.arange(x1 - x0)[None, ::-1]),
                      np.minimum(np.arange(y1 - y0)[:, None], np.arange(y1 - y0)[::-1, None]))
    return np.maximum(glow * np.clip(fade / 12, 0, 1), frame)


def rect(x, y, w, h):
    return [(x - w, y - h), (x + w, y - h), (x + w, y + h), (x - w, y + h)]


def tapered(x, y, top, bottom, h):
    return [(x - top, y - h), (x + top, y - h), (x + bottom, y + h), (x - bottom, y + h)]


def chamfered(x, y, w, h, cx, cy):
    return [(x - w + cx, y - h), (x + w - cx, y - h), (x + w, y - h + cy), (x + w, y + h - cy), (x + w - cx, y + h), (x - w + cx, y + h),
            (x - w, y + h - cy), (x - w, y - h + cy)]


def hexagon(x, y, w, h, shoulder):
    return [(x, y - h), (x + w, y - shoulder), (x + w, y + shoulder), (x, y + h), (x - w, y + shoulder), (x - w, y - shoulder)]


def lying(x, y, w, h, point):
    return [(x - w + point, y - h), (x + w - point, y - h), (x + w, y), (x + w - point, y + h), (x - w + point, y + h), (x - w, y)]


def disc(x, y, r):
    return [(x + r * math.cos(a), y + r * math.sin(a)) for a in np.linspace(0, 2 * math.pi, 65)[:-1]]


# The slots of each page in the order of the code that fills them
# (oot3d_play_ui.cpp).
def item_slots():
    out = [[(150, 256), (282, 256), (270, 562), (132, 562)], tapered(375, 332, 69, 59, 78), rect(201, 651, 71, 57),
           [(300, 446), (392, 446), (446, 577), (392, 708), (300, 708), (344, 577)],
           [(890, 256), (1210, 256), (1300, 346), (1300, 562), (1210, 652), (890, 652)]]
    out += [[(530, y), (566, y - 39), (850, y - 39), (850, y + 39), (566, y + 39)] for y in (587, 685, 783)]
    out += [[(934, 686), (1258, 686), (1300, 864), (892, 864)], [(530, 256), (850, 256), (850, 414), (750, 522), (530, 522)]]
    out += [rect(202, 848, 72, 70), rect(372, 848, 72, 70), lying(202, 1014, 74, 70, 38), lying(372, 1014, 74, 70, 38)]
    out += [hexagon(600 + 170 * i, 983, 72, 101, 51) for i in range(3)]
    out += [[(x - 50, 1140), (x + 50, 1140), (x + 74, 1190), (x + 74, 1360), (x - 74, 1360), (x - 74, 1190)] for x in (202, 402, 602, 802)]
    return out + [chamfered(1192, 986, 100, 86, 40, 42), rect(1192, 1250, 92, 90)]


def gear_slots():
    out = [rect(x, 412, 84, 156) for x in (1932, 2140, 2348)]
    out += [hexagon(x, 732, 94, 130, 76) for x in (1932, 2140, 2348)]
    out += [tapered(x, 1012, 86, 100, 114) for x in (1932, 2140, 2348)]
    return out + [[(276, y - 96), (484, y - 96), (484, y + 62), (380, y + 106), (276, y + 62)] for y in (396, 696, 996)]


def collection_slots():
    out = [chamfered(1240, y, 98, 98, 34, 34) for y in (400, 720, 1040)]
    out += [disc(1687 + 186 * math.sin(i * math.pi / 3), 560 - 186 * math.cos(i * math.pi / 3), 74) for i in range(6)]
    out += [hexagon(x, 1050, 78, 96, 42) for x in (1505, 1687, 1869)]
    return out + [rect(x, y, 80, 80) for y in (330, 540, 750, 960) for x in (2130, 2340)]


def system_slots():
    return [lying(470, y, 320, 56, 40) for y in (330, 466, 652, 788, 974)]


def carved(draw):
    layer = Layer()
    draw(layer)
    return wood(layer.done())


def frame(layer, x0, y0, x1, y1):
    layer.pen.rounded_rectangle((x0 * 2, y0 * 2, x1 * 2, y1 * 2), radius=30, outline=255, width=8)


def dark_side(image, edge, left):
    """The plain dark part of a page, where one thing is shown large."""
    xs, ys = np.arange(W)[None].astype("f4"), np.arange(H)[:, None]
    side = smooth(edge - 2, edge + 2, xs)
    side = np.repeat(1 - side if left else side, H, 0)
    centre = edge / 2 if left else (edge + W) / 2
    glow = np.exp(-(((xs - centre) / 520) ** 2 + ((ys - 560) / 360) ** 2))
    image = over(image, (np.array((11, 8, 6), "f4") + np.array((21, 15, 10), "f4") * glow[..., None]) * (0.55 + 0.9 * GRAIN[..., None]) + GRIT[..., None], side)
    line = np.repeat(np.clip(3 - np.abs(xs - edge), 0, 1), H, 0)
    return over(image, (84, 63, 42), line)


def items_page():
    def carving(layer):
        vine(layer, 54, 316, 54, 1420, 26, 84, 9)
        vine(layer, 488, 268, 488, 706, 21, 63, 7.5)
        vine(layer, 136, 744, 440, 744, 16, 51, 6.5)
        vine(layer, 136, 1112, 1310, 1112, 17, 53, 6.5)
        frame(layer, 104, 222, 1346, 1400)

    return dark_side(carved(carving), 1394, False), None


def equipment_page():
    def carving(layer):
        for x in (54, 2506):
            vine(layer, x, 316, x, 1420 if x < W / 2 else 1310, 26, 84, 9)
        for y in (546, 846):
            vine(layer, 268, y, 492, y, 17, 56, 6.5)
        layer.pen.ellipse([v * 2 for v in (716, 96, 1844, 1560)], outline=255, width=12)
        for side in (1, -1):
            for y, cy, turn, start in ((330, 312, -1, 0.2), (1330, 1356, 1, -0.2)):
                x = 806 if side > 0 else W - 806
                angle = start if side > 0 else math.pi - start
                layer.stroke(spiral(x, cy, 56, angle, turn * side, 12, 1.7))

    image = carved(carving)
    # Link stands in the opening; only the shade round him belongs to it.
    yy, xx = np.mgrid[0:H, 0:W].astype("f4")
    hole = 1 - smooth(0.992, 1.0, ((xx - 1280) / 548) ** 2 + ((yy - 828) / 716) ** 2)
    shade = smooth(0.04, 1.0, ((xx - 1280) / 470) ** 2 + ((yy - 700) / 620) ** 2)
    shade = np.maximum(shade * 0.96, np.maximum(smooth(985, 1080, yy), 1 - smooth(190, 330, yy)))
    return over(image, (4, 3, 3), hole), 1 - hole * (1 - shade)


def collection_page():
    def carving(layer):
        vine(layer, 2506, 316, 2506, 1310, 26, 84, 9)
        vine(layer, 1390, 268, 1390, 1220, 21, 63, 7.5)
        vine(layer, 1984, 268, 1984, 1220, 21, 63, 7.5)
        for y in (560, 880):
            vine(layer, 1150, y, 1330, y, 16, 51, 6.5)
        frame(layer, 1100, 222, 2456, 1240)
        for r in (94, 276):
            layer.pen.ellipse([v * 2 for v in (1687 - r, 560 - r, 1687 + r, 560 + r)], outline=255, width=10)
        for i in range(3):
            a = i * 2 * math.pi / 3 - math.pi / 2
            layer.stroke(spiral(1687 + 42 * math.cos(a), 560 + 42 * math.sin(a), 34, a + math.pi, 1, 9, 1.4))

    return dark_side(carved(carving), 1056, True), None


def system_page():
    def carving(layer):
        vine(layer, 54, 316, 54, 1420, 26, 84, 9)
        vine(layer, 2506, 316, 2506, 1310, 26, 84, 9)
        for y in (559, 881):
            vine(layer, 250, y, 690, y, 17, 55, 6.5)

    image = carved(carving)
    slot(image, chamfered(1669, 700, 760, 430, 46, 46))
    return image, None


# Majora's Mask: the items stand round a clock, the masks in places cut like
# faces (titles/mm3d/play/mm3d_play_catalogue.cpp fills them).
CLOCK = (725, 646)


def face(x, y, w, h):
    return [(x - w * 0.62, y - h), (x + w * 0.62, y - h), (x + w, y - h * 0.5), (x + w * 0.88, y + h * 0.3), (x + w * 0.4, y + h),
            (x - w * 0.4, y + h), (x - w * 0.88, y + h * 0.3), (x - w, y - h * 0.5)]


def majora_item_slots():
    out = [disc(CLOCK[0] + 322 * math.sin(i * math.pi / 6), CLOCK[1] - 322 * math.cos(i * math.pi / 6), 73) for i in range(12)]
    out += [hexagon(186 + 119 * i, 1240, 54, 92, 48) for i in range(7)]
    return out + [chamfered(x, 1240, 54, 74, 22, 22) for x in (1032, 1150, 1268)]


def majora_mask_slots():
    out = [face(x, 400, 122, 136) for x in (274, 575, 876, 1177)]
    return out + [face(250 + 237 * (i % 5), 698 + 194 * (i // 5), 86, 88) for i in range(20)]


def majora_collection_slots():
    out = [chamfered(1240, y, 98, 98, 34, 34) for y in (400, 720, 1040)]
    out += [disc(1687 + 184 * math.sin(i * math.pi / 2), 560 - 184 * math.cos(i * math.pi / 2), 78) for i in range(4)] + [disc(1687, 560, 74)]
    out += [hexagon(x, 1050, 78, 96, 42) for x in (1505, 1687, 1869)]
    out += [lying(2235, 330, 184, 80, 50)] + [disc(x, y, 80) for y in (540, 750) for x in (2130, 2340)]
    return out + [chamfered(x, 1000, 86, 108, 30, 30) for x in (2130, 2340)]


def majora_items_page():
    def carving(layer):
        x, y = CLOCK
        vine(layer, 54, 316, 54, 1420, 26, 84, 9)
        vine(layer, 136, 1096, 1310, 1096, 17, 53, 6.5)
        frame(layer, 104, 222, 1346, 1400)
        for r, w in ((226, 12), (204, 6), (408, 10)):
            layer.pen.ellipse([v * 2 for v in (x - r, y - r, x + r, y + r)], outline=255, width=w)
        for i in range(60):
            a, long = i * math.pi / 30, i % 5 == 0
            layer.stroke([(x + math.sin(a) * r, y - math.cos(a) * r, 8 if long else 4) for r in (168 if long else 184, 200)])
        # The sun and the moon share its middle.
        layer.stroke([(x + math.cos(a) * 92, y + math.sin(a) * 92, 9) for a in np.linspace(0, 2 * math.pi, 90)])
        for i in range(16):
            a = i * math.pi / 8 + math.pi / 16
            layer.stroke([(x + math.cos(a) * 104, y + math.sin(a) * 104, 11), (x + math.cos(a + 0.1) * (150 if i % 2 else 134), y + math.sin(a + 0.1) * (150 if i % 2 else 134), 2)])
        layer.stroke([(x + 20 + math.cos(a) * 62, y + math.sin(a) * 74, 4 + 9 * abs(math.sin((a - math.pi / 2) / 2 * 2))) for a in np.linspace(math.pi * 0.5, math.pi * 1.5, 50)])
        layer.stroke(spiral(x + 22, y, 40, math.pi, 1, 7, 1.3))
        for sx in (1, -1):
            for sy in (1, -1):
                angle = math.atan2(-sy, -sx)
                layer.stroke(spiral(x + sx * 520, y + sy * 318, 62, angle, sx * sy, 11, 1.7))
                layer.stroke(spiral(x + sx * 554, y + sy * 196, 32, angle, -sx * sy, 8, 1.5))

    return dark_side(carved(carving), 1394, False), None


def majora_masks_page():
    def carving(layer):
        vine(layer, 54, 316, 54, 1420, 26, 84, 9)
        vine(layer, 136, 574, 1310, 574, 15, 47, 6)
        frame(layer, 104, 222, 1346, 1400)
        for x in (424, 725, 1026):
            layer.stroke([(x, 300, 3), (x, 400, 9), (x, 500, 3)])
            for side in (1, -1):
                layer.stroke(spiral(x + side * 2, 400 + side * 40, 20, math.pi if side > 0 else 0, 1, 6, 1.2))

    return dark_side(carved(carving), 1394, False), None


def majora_collection_page():
    def carving(layer):
        vine(layer, 2506, 316, 2506, 1310, 26, 84, 9)
        vine(layer, 1390, 268, 1390, 1220, 21, 63, 7.5)
        vine(layer, 1984, 268, 1984, 1220, 21, 63, 7.5)
        for y in (560, 880):
            vine(layer, 1150, y, 1330, y, 16, 51, 6.5)
        frame(layer, 1100, 222, 2456, 1240)
        for r in (91, 272):
            layer.pen.ellipse([v * 2 for v in (1687 - r, 560 - r, 1687 + r, 560 + r)], outline=255, width=10)
        for i in range(4):
            a = i * math.pi / 2 + math.pi / 4
            layer.stroke(spiral(1687 + 182 * math.cos(a), 560 + 182 * math.sin(a), 42, a + math.pi, 1, 9, 1.5))

    return dark_side(carved(carving), 1056, True), None


PAGES = {"items": (items_page, item_slots), "equipment": (equipment_page, gear_slots), "collection": (collection_page, collection_slots),
         "system": (system_page, system_slots), "majora_items": (majora_items_page, majora_item_slots),
         "majora_masks": (majora_masks_page, majora_mask_slots), "majora_collection": (majora_collection_page, majora_collection_slots)}
# The pages where something is worn or held.
GOLDEN = ("items", "equipment", "majora_items", "majora_masks")


def paper(w, h, x=0, y=0, coverage=None):
    v = 0.70 + 0.62 * (PAPER[y:y + h, x:x + w] - 0.5) + 0.22 * (FIBRE[y:y + h, x:x + w] - 0.5)
    v = v * (1.12 - 0.34 * np.clip(np.arange(h)[:, None] / 190, 0, 1))
    if coverage is not None:
        v = v * (1 - 0.45 * np.clip(2 * (1 - blur(coverage, 5)), 0, 1))
    return np.array((176, 138, 92), "f4") * np.clip(v, 0.1, 1.6)[..., None]


def tongue(layer, mirror, x, y, cx, cy, r, w):
    """A strip leaves the torn edge at (x, y), falls towards the corner and rolls up at (cx, cy)."""
    points = []
    for t in np.linspace(0, 1, 24):
        a, b, c = (1 - t) ** 2, 2 * t * (1 - t), t * t
        points.append((a * x + b * (cx + r * 1.02) + c * (cx + r), a * y + b * (y + 6) + c * cy, w * (2.4 - 1.3 * t)))
    points += spiral(cx, cy, r, 0, 1, w, 1.45, 1.15)[1:]
    layer.stroke([(mirror(px), py, pw) for px, py, pw in points])


HEADER = 330


def shadowed(color, coverage, reach, strength, drop):
    """Colour and coverage of a piece together with its soft shadow."""
    shadow = np.roll(blur(coverage, reach), drop, 0) * strength
    shadow[:drop] = 0
    alpha = coverage + shadow * (1 - coverage)
    return color * (coverage / np.maximum(alpha, 1e-3))[..., None], alpha


def header():
    xs = np.arange(W)
    u = np.abs(xs / W * 2 - 1)
    torn = noise(W, 64, 40, 4)[30] - 0.5

    def edge(at):
        return 134 + 48 * at ** 2.4

    line = edge(u) + torn * 16 * smooth(0.3, 0.8, u)
    layer = Layer(W, HEADER)
    layer.polygon([(0, 0)] + [(x, line[x]) for x in xs] + [(W, 0)])
    for side in (1, -1):
        for x, cx, cy, r, w in ((372, 300, 192, 25, 12), (262, 186, 216, 33, 15), (140, 62, 234, 42, 19)):
            tongue(layer, (lambda v: v) if side > 0 else (lambda v: W - v), x, edge(abs(x / W * 2 - 1)) - 8, cx, cy, r, w)
    coverage = layer.done()
    return shadowed(paper(W, HEADER, coverage=coverage), coverage, 14, 0.75, 12)


# The parts of other sizes, packed on one sheet. Two texels a dp.
def band():
    """The torn strip behind the settings menu's pages; its right end rolls up."""
    w, h = 1700, 270
    torn, xs = noise(w, 64, 26, 4)[30] - 0.5, np.arange(w - 150)
    line = 168 + torn[: w - 150] * 20 + 14 * (xs / w) ** 3
    layer = Layer(w, h)
    layer.polygon([(0, 0)] + [(x, line[x]) for x in xs] + [(w - 128, 120), (w - 142, 70), (w - 122, 0)])
    tongue(layer, lambda v: w - v, 210, 160, 62, 176, 46, 22)
    tongue(layer, lambda v: w - v, 330, 164, 222, 208, 27, 13)
    coverage = layer.done()
    return shadowed(paper(w, h, 300, 200, coverage), coverage, 12, 0.7, 10)


def tab():
    w, h = 300, 190
    layer = Layer(w, h)
    layer.polygon([(1, 0), (w - 1, 0), (w - 4, h - 4), (4, h - 4)])
    v = (0.62 + 0.75 * PAPER[600:600 + h, 300:300 + w]) * (1.1 - 0.35 * np.arange(h)[:, None] / h)
    return np.array((92, 48, 28), "f4") * v[..., None], layer.done()


def piece(points, w, h, gold=False):
    global GRAIN
    image = np.zeros((H, W, 3), "f4")
    slot(image, points, gold)
    layer = Layer(w, h)
    layer.polygon(grown(points, 4))
    return image[:h, :w].copy(), layer.done()


def ringed(points, w, h):
    x0, y0, _, _ = bounds(points, RING)
    assert (x0, y0) == (0, 0)
    coverage = ring(points)
    assert coverage.shape == (h, w)
    return None, coverage


def arrow(w, h, points, color):
    layer = Layer(w, h)
    layer.polygon(points)
    return shadowed(np.broadcast_to(np.asarray(color, "f4"), (h, w, 3)).copy(), layer.done(), 3, 0.7, 2)


def rule_end():
    layer = Layer(48, 40)
    layer.stroke([(47, 12, 4), (24, 12, 4)] + spiral(20, 21, 9, -math.pi / 2, -1, 5, 1.1, 1.2))
    return shadowed(np.broadcast_to(np.array((158, 138, 108), "f4"), (40, 48, 3)).copy(), layer.done(), 3, 0.7, 1)


def plaque():
    return piece(lying(220, 60, 212, 52, 38), 440, 120)


def capsule(x, y, w, h):
    """Round ends, as the answers to a question have."""
    arc = np.linspace(-math.pi / 2, math.pi / 2, 25)
    return ([(x + w - h + h * math.cos(a), y + h * math.sin(a)) for a in arc] +
            [(x - w + h - h * math.cos(a), y - h * math.sin(a)) for a in arc])


def answer():
    """See-through like the message box, its edge as uneven, a fine line inside."""
    w, h = 440, 120
    wander = noise(440, 16, 24, 2) - 0.5
    points = [(x + 5 * wander[3, int(min(x, w - 1))], y + 6 * wander[8 if y < h / 2 else 12, int(min(x, w - 1))])
              for x, y in capsule(w / 2, h / 2, w / 2 - 8, h / 2 - 8)]
    body = Layer(w, h)
    body.polygon(points)
    lines = []
    for by in (-9, -12):
        layer = Layer(w, h)
        layer.polygon(capsule(w / 2, h / 2, w / 2 - 8 + by, h / 2 - 8 + by))
        lines.append(layer.done())
    a, line = blur(body.done(), 1.0), np.clip(lines[0] - lines[1], 0, 1)
    color = np.array((36, 28, 20), "f4") * (0.86 + 0.28 * noise(w, h, 5, 4)[..., None])
    return over(color, (120, 98, 68), line * 0.55), a * (0.90 + 0.06 * line)


def chevrons():
    layer = Layer(76, 72)
    for x in (4, 34):
        layer.polygon([(x, 6), (x + 14, 6), (x + 34, 36), (x + 14, 66), (x, 66), (x + 19, 36)])
    return shadowed(np.broadcast_to(np.array((255, 255, 255), "f4"), (72, 76, 3)).copy(), layer.done(), 4, 0.8, 2)


def heart(full):
    """One heart of Link's strength, lit from the top left like the wood."""
    w, h = 72, 68
    t = np.linspace(0, 2 * math.pi, 120)
    points = [(36 + 1.86 * 16 * math.sin(a) ** 3, 30 - 1.86 * (13 * math.cos(a) - 5 * math.cos(2 * a) - 2 * math.cos(3 * a) - math.cos(4 * a))) for a in t[:-1]]
    middle = (36, 32)

    def cover(by):
        layer = Layer(w, h)
        layer.polygon([(middle[0] + (x - middle[0]) * by, middle[1] + (y - middle[1]) * by) for x, y in points])
        return layer.done()

    outer, inner = cover(1.0), cover(0.80)
    yy, xx = np.mgrid[0:h, 0:w].astype("f4")
    if full:
        light = np.clip(1.16 - ((xx - 24) ** 2 + (yy - 20) ** 2) / 2100, 0.42, 1.2)[..., None]
        color = np.array((214, 44, 40), "f4") * light
        shine = np.exp(-(((xx - 22) / 6.5) ** 2 + ((yy - 20) / 4.5) ** 2))[..., None]
        color = color + (np.array((255, 226, 210), "f4") - color) * shine * 0.75
        rim = (58, 16, 14)
    else:
        color, rim = np.broadcast_to(np.array((40, 27, 20), "f4"), (h, w, 3)).copy(), (104, 80, 56)
    return shadowed(over(np.broadcast_to(np.asarray(rim, "f4"), (h, w, 3)).copy(), color, inner), outer, 3, 0.6, 2)


def rupee():
    w, h = 56, 92
    gem = [(28, 4), (50, 24), (50, 66), (28, 86), (6, 66), (6, 24)]
    face = [(28, 22), (38, 31), (38, 59), (28, 68), (18, 59), (18, 31)]
    shades = [(150, 238, 132), (62, 158, 70), (34, 108, 50), (26, 88, 42), (84, 190, 84), (176, 246, 150)]
    color, layer = np.zeros((h, w, 3), "f4"), Layer(w, h)
    layer.polygon(gem)
    for i, shade in enumerate(shades):
        side = Layer(w, h)
        side.polygon([gem[i], gem[(i + 1) % 6], face[(i + 1) % 6], face[i]])
        color = over(color, shade, np.clip(side.done() * 1.2, 0, 1))
    middle = Layer(w, h)
    middle.polygon(face)
    color = over(color, (104, 214, 100), middle.done())
    inner = Layer(w, h)
    inner.polygon(grown(gem, -2.5))
    return shadowed(over(np.broadcast_to(np.array((16, 52, 26), "f4"), (h, w, 3)).copy(), color, inner.done()), layer.done(), 3, 0.6, 2)


PARTS = {
    "Band": band, "Tab": tab, "Plaque": plaque,
    "PlaqueGold": lambda: piece(lying(220, 60, 212, 52, 38), 440, 120, True),
    "PlaqueRing": lambda: ringed(lying(RING + 212, RING + 52, 212, 52, 38), 424 + 2 * RING, 104 + 2 * RING),
    "Square": lambda: piece(rect(100, 100, 92, 92), 200, 200), "SquareGold": lambda: piece(rect(100, 100, 92, 92), 200, 200, True),
    "SquareRing": lambda: ringed(rect(RING + 90, RING + 90, 90, 90), 180 + 2 * RING, 180 + 2 * RING),
    "ArrowLeft": lambda: arrow(44, 72, [(6, 36), (36, 6), (28, 36), (36, 66)], (250, 246, 236)),
    "ArrowRight": lambda: arrow(44, 72, [(38, 36), (8, 6), (16, 36), (8, 66)], (250, 246, 236)),
    "RuleEnd": rule_end,
    "Answer": answer, "AnswerRing": lambda: ringed(capsule(RING + 212, RING + 52, 212, 52), 424 + 2 * RING, 104 + 2 * RING),
    "Chevrons": chevrons, "Heart": lambda: heart(True), "HeartEmpty": lambda: heart(False), "Rupee": rupee,
}


W2, ROW = 2048, 504  # a plate's texels; the sheet has four, 512 apart


def torn_box(w, h, end):
    """A see-through brown box: long sides a little uneven, ends torn in steps to a point, scrollwork
    just visible on them. `end` is how far the ends reach in."""
    half, margin = h / 2, 8
    steps = ((0.0, 0.0), (0.12, 0.15), (0.30, 0.27), (0.52, 0.38), (0.78, 0.60), (1.0, 1.0))
    wander = noise(512, 64, 34, 2) - 0.5

    def side(row, mirrored):
        """One end, from the top down, each step a shallow bite."""
        points = []
        for v in (-1, 1):
            part = []
            for (t0, d0), (t1, d1) in zip(steps, steps[1:]):
                for k in range(12):
                    q = k / 12
                    t, d = t0 + (t1 - t0) * q, d0 + (d1 - d0) * q
                    bite = math.sin(q * math.pi) * (0.055 if t1 < 1 else -0.045)
                    rough = wander[(row * 8 + (3 if v > 0 else 0)) % 64, int(t * 500)] * 9
                    part.append((margin + (end - margin) * (d + bite) + rough, half + v * (half - margin) * t))
            points += part[::-1] if v < 0 else part[1:]
        return [(w - x, y) for x, y in points] if mirrored else points

    def rim(row, y):
        return [(x, y + (wander[row, int(x / w * 511)]) * 9) for x in np.linspace(end, w - end, 160)]

    outline = side(1, False) + rim(20, h - margin) + side(2, True)[::-1] + rim(30, margin)[::-1]
    body, scroll = Layer(w, h), Layer(w, h)
    body.polygon(outline)
    k = h / 512
    for mirrored in (False, True):
        def at(points):
            return [((w - x) if mirrored else x, y, q) for x, y, q in points]
        for v in (-1, 1):
            # Two sprays from the point: a long one that ends in a large curl under the corner,
            # with a leaf and a small curl on its back, and a short one that folds inwards.
            def place(d, t):
                return margin + (end - margin) * d, half + v * (half - margin) * t
            def curve(p0, p1, p2, w0, w1):
                q = np.linspace(0, 1, 40)
                return [((1 - t) ** 2 * p0[0] + 2 * t * (1 - t) * p1[0] + t * t * p2[0],
                         (1 - t) ** 2 * p0[1] + 2 * t * (1 - t) * p1[1] + t * t * p2[1], (w0 + (w1 - w0) * t) * k) for t in q]
            scroll.stroke(at(curve(place(0.24, 0.02), place(0.42, 0.42), place(0.74, 0.62), 4, 9)))
            x, y = place(0.74, 0.62)
            scroll.stroke(at(spiral(x + 6 * k, y + v * 44 * k, 44 * k, -v * math.pi / 2, v, 9 * k, 1.5, 1.2)))
            scroll.stroke(at(curve(place(0.74, 0.62), place(1.0, 0.56), place(1.22, 0.70), 9, 2)))
            x, y = place(0.50, 0.34)
            scroll.stroke(at(spiral(x + 25 * k, y, 25 * k, math.pi, v, 7 * k, 1.3, 1.2)))
            scroll.stroke(at(curve(place(0.24, 0.02), place(0.50, 0.03), place(0.62, 0.12), 4, 7)))
            x, y = place(0.62, 0.12)
            scroll.stroke(at(spiral(x, y + v * 17 * k, 17 * k, -v * math.pi / 2, v, 6 * k, 1.2, 1.2)))
    a, g = blur(body.done(), 1.2), blur(scroll.done(), 1.0)
    inner = np.clip(blur(a, 16) * 2 - 1, 0, 1)
    cloud = noise(w, h, 9, 4)[..., None]
    color = np.array((38, 30, 21), "f4") * (0.86 + 0.28 * cloud) * (0.62 + 0.38 * inner)[..., None]
    color = over(color, (104, 84, 57), g * 0.5)
    return color, a * (0.90 - 0.10 * inner + 0.06 * g)


def plates():
    """The boxes behind the game's messages, eight times the size of its own sheet:
    talk, a wooden sign, the ocarina's staff (the game's lines and clef go on top) and the small box."""
    color, coverage = np.zeros((2048, W2, 3), "f4"), np.zeros((2048, W2), "f4")

    def put(row, c, a):
        color[row * 512:row * 512 + ROW], coverage[row * 512:row * 512 + ROW] = c, a

    for row in (0, 2, 3):
        put(row, *torn_box(W2, ROW, 168))
    # The sign: three boards with worn ends, a line cut round the writing.
    cut, a = Layer(W2, ROW), Layer(W2, ROW)
    worn = noise(ROW, 64, 14, 4)[20] - 0.5
    ends = [(14 + 26 * worn[y] + (12 if min(abs(y - 168), abs(y - 336)) < 5 else 0), y) for y in range(6, ROW - 6)]
    other = [(W2 - 14 + 26 * worn[ROW - 1 - y] - (12 if min(abs(y - 168), abs(y - 336)) < 5 else 0), y) for y in range(6, ROW - 6)]
    a.polygon(ends + other[::-1])
    for y in (168, 336):
        cut.stroke([(x, y + 5 * math.sin(x / 230 + y), 5) for x in range(0, W2 + 1, 32)])
    for x in (46, W2 - 46):
        vine(cut, x, 40, x, ROW - 40, 17, 56, 6)
    planks = np.asarray(Image.fromarray(GRAIN[:126, :W2]).resize((W2, ROW), Image.BICUBIC)) * 0.4 + 0.6 * np.asarray(
        Image.fromarray(noise(256, ROW, 22, 4)).resize((W2, ROW), Image.BICUBIC))
    height = blur(cut.done(), 2)
    gy, gx = np.gradient(height + planks * 0.35)
    v = 0.78 + 0.62 * (planks - 0.5) - 0.3 * height - (gx + gy) * 3
    cover = a.done()
    v = v * (1 - 0.5 * np.clip(2 * (1 - blur(cover, 9)), 0, 1))
    put(1, np.array((84, 55, 32), "f4") * np.clip(v, 0.1, 1.7)[..., None], cover)
    return color, coverage


FILE_PIXEL = 8  # texels to a pixel of the game's file screen sheet, 512 x 256
FILE_BOARD, FILE_BOARD_GOLD = (0, 152, 288, 44), (0, 256, 288, 44)
FILE_HEADING = (268, 203, 20, 34)
FILE_BUTTONS = ((20, 200, 120, 48), (160, 200, 96, 32), (80, 56, 120, 48), (80, 104, 120, 48), (144, 24, 80, 32), (256, 0, 80, 32),
                (392, 0, 120, 48), (392, 48, 120, 48), (392, 96, 120, 48))


def files():
    """The boards of the file screen in the places they have on the game's sheet, and below them the
    board of a chosen file."""
    w, h = 512 * FILE_PIXEL, 304 * FILE_PIXEL
    color, coverage = np.zeros((h, w, 3), "f4"), np.zeros((h, w), "f4")

    def put(cell, c, a):
        x, y, cw, ch = (v * FILE_PIXEL for v in cell)
        color[y:y + ch, x:x + cw], coverage[y:y + ch, x:x + cw] = c, a

    bw, bh = FILE_BOARD[2] * FILE_PIXEL, FILE_BOARD[3] * FILE_PIXEL
    cut, shape, rim = Layer(bw, bh), Layer(bw, bh), Layer(bw, bh)
    outline = lying(bw / 2, bh / 2, bw / 2 - 8, bh / 2 - 8, 60)
    shape.polygon(outline)
    rim.polygon(grown(outline, -9))
    # Carved between the name and the hearts; the numbers stand at the left end.
    vine(cut, 160 * FILE_PIXEL, 54, 160 * FILE_PIXEL, bh - 54, 22, 62, 7)
    height = blur(cut.done(), 2)
    grain = np.asarray(Image.fromarray(noise(512, bh, 26, 4)).resize((bw, bh), Image.BICUBIC))
    gy, gx = np.gradient(height + grain * 0.3)
    v = 0.86 + 0.6 * (grain - 0.5) - 0.25 * height - (gx + gy) * 3
    a, inner = shape.done(), rim.done()
    v = v * (1 - 0.4 * np.clip(2 * (1 - blur(inner, 12)), 0, 1))
    board = np.array((74, 50, 31), "f4") * np.clip(v, 0.1, 1.8)[..., None]
    for cell, line in ((FILE_BOARD, (128, 98, 64)), (FILE_BOARD_GOLD, (224, 178, 82))):
        put(cell, over(board, line, np.clip(a - inner, 0, 1)), a)

    for cell in FILE_BUTTONS:
        cw, ch = cell[2] * FILE_PIXEL, cell[3] * FILE_PIXEL
        shape = lying(cw / 2, ch / 2, cw / 2 - 10, ch / 2 - 10, ch * 0.3)
        put(cell, *piece(shape, cw, ch))

    # The heading's plate: its left end, the game mirrors it and stretches the last column between.
    cw, ch = FILE_HEADING[2] * FILE_PIXEL, FILE_HEADING[3] * FILE_PIXEL
    c, a = torn_box(cw * 4, ch, 78)
    c, a = c[:, :cw].copy(), a[:, :cw].copy()
    c[:, -12:], a[:, -12:] = c[:, -13:-12], a[:, -13:-12]
    put(FILE_HEADING, c, np.minimum(a * 1.15, 1))
    return color, coverage


def pack(sizes, width):
    """Shelves, tallest first; the places in the order given and the height."""
    places, x, y, row = [None] * len(sizes), 2, 2, 0
    for index in sorted(range(len(sizes)), key=lambda i: -sizes[i][1]):
        w, h = sizes[index]
        if x + w + 2 > width:
            x, y, row = 2, y + row + 4, 0
        places[index] = (x, y)
        x += w + 4
        row = max(row, h)
    return places, (y + row + 5) // 4 * 4


def jpeg(color, quality=84):
    out = io.BytesIO()
    Image.fromarray(np.clip(color, 0, 255).astype("u1")).save(out, "JPEG", quality=quality, optimize=True, subsampling=0)
    return out.getvalue()


def png(coverage):
    out = io.BytesIO()
    Image.fromarray(np.round(np.clip(coverage, 0, 1) * 255).astype("u1")).save(out, "PNG", optimize=True)
    return out.getvalue()


def spread(color, coverage):
    """Carries the colour past the edge, so that neither JPEG nor the filter brings black in."""
    weight = np.clip(coverage, 0, 1)
    soft = np.stack([blur(color[..., c] / 255 * weight, 5) * 255 for c in range(3)], -1)
    total = blur(weight, 5)
    around = soft / np.maximum(total, 4e-3)[..., None]
    return np.where((coverage > 0.02)[..., None], color, around)


def carving(w, h, draw):
    """What a carving does to plain wood, to lay over any piece of it."""
    layer = Layer()
    draw(layer)
    cut, plain = wood(layer.done())[:h, :w], np.maximum(wood(np.zeros((H, W), "f4"))[:h, :w], 1)
    lit, light = np.max((cut - plain) / (np.array((176, 128, 84), "f4") - plain), -1), np.array((176, 128, 84), "f4")
    dark = 1 - np.min(cut / plain, -1)
    a = np.clip(np.maximum(lit, dark), 0, 1)
    return light * (lit > dark)[..., None], np.where(a < 0.015, 0, a)


def launcher(parts):
    """The launcher (tools/triaevum_forge) wears the same paper, wood and plates."""
    folder = HERE.parents[2] / "triaevum_forge/crates/forge-desktop/assets"
    folder.mkdir(exist_ok=True)

    def save(name, color, coverage):
        picture = np.dstack([np.clip(color, 0, 255), coverage * 255]).astype("u1")
        Image.fromarray(picture, "RGBA").save(folder / name, optimize=True)

    c, a = parts["Band"]
    save("paper_band.png", spread(c, a), a)
    planks = wood(np.zeros((H, W), "f4"))[:900, 200:1500]
    Image.fromarray(np.clip(planks, 0, 255).astype("u1")).resize((1040, 720), Image.LANCZOS).save(folder / "wood.jpg", quality=88)
    # The scrollwork: one turn that repeats down a page's side, and a short piece between two parts of a page.
    c, a = carving(80, 1100, lambda layer: vine(layer, 40, 40, 40, 40 + 84 * 12, 26, 84, 9))
    pieces = {name: parts[name] for name in ("Plaque", "PlaqueGold", "PlaqueRing", "Tab", "RuleEnd")}
    # A little lighter: the launcher writes on it in plain dark letters.
    pieces["PlaqueGold"] = (np.clip(parts["PlaqueGold"][0] * 1.32, 0, 255), parts["PlaqueGold"][1])
    pieces["VineDown"] = (c[40 + 84 * 4:40 + 84 * 6], a[40 + 84 * 4:40 + 84 * 6])
    pieces["VineAcross"] = carving(480, 56, lambda layer: vine(layer, 20, 28, 460, 28, 17, 55, 6.5))
    places, height = pack([(a.shape[1], a.shape[0]) for _, a in pieces.values()], 1024)
    color, coverage = np.zeros((height, 1024, 3), "f4"), np.zeros((height, 1024), "f4")
    for (x, y), (name, (c, a)) in zip(places, pieces.items()):
        h, w = a.shape
        if c is None:
            c = np.array((150, 180, 255), "f4") + np.array((105, 75, 0), "f4") * smooth(0.8, 1.0, a)[..., None]
        color[y:y + h, x:x + w] = c if name.startswith("Vine") else spread(c, a)
        coverage[y:y + h, x:x + w] = a
        print(f"{name}: {x}, {y}, {w}, {h}")
    save("parts.png", color, coverage)
    print("launcher sheet", 1024, height)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--preview", type=Path)
    parser.add_argument("--launcher", action="store_true", help="paint the launcher's pictures only")
    arguments = parser.parse_args()
    if arguments.launcher:
        return launcher({name: paint() for name, paint in PARTS.items()})
    pictures, layout = {}, []
    golds, rings = [], []
    for name, (paint, slots) in PAGES.items():
        image, coverage = paint()
        shapes = slots()
        for points in shapes:
            slot(image, points)
        pictures[f"page_{name}"] = (image, coverage)
        rows = []
        for points in shapes:
            x0, y0, x1, y1 = bounds(points)
            gold = None
            if name in GOLDEN:
                worn = image.copy()
                slot(worn, points, True)
                gold = len(golds)
                golds.append(worn[y0 - 8:y1 + 8, x0 - 8:x1 + 8])
            rows.append((x0, y0, x1 - x0, y1 - y0, gold, len(rings)))
            rings.append(ring(points))
        layout.append((name, rows))
    gold_places, gold_height = pack([(g.shape[1], g.shape[0]) for g in golds], 1024)
    gold_sheet = np.zeros((gold_height, 1024, 3), "f4")
    for (x, y), g in zip(gold_places, golds):
        # One more texel around for the filter.
        gold_sheet[y - 1:y + g.shape[0] + 1, x - 1:x + g.shape[1] + 1] = np.pad(g, ((1, 1), (1, 1), (0, 0)), "edge")
    ring_places, ring_height = pack([(r.shape[1], r.shape[0]) for r in rings], 2048)
    ring_sheet = np.zeros((ring_height, 2048), "f4")
    for (x, y), r in zip(ring_places, rings):
        ring_sheet[y:y + r.shape[0], x:x + r.shape[1]] = r
    pictures["gold"], pictures["rings"] = (gold_sheet, None), (None, ring_sheet)
    pictures["header"] = header()
    pictures["plates"] = plates()
    pictures["files"] = files()

    parts = {name: paint() for name, paint in PARTS.items()}
    part_places, part_height = pack([(p[1].shape[1], p[1].shape[0]) for p in parts.values()], 2048)
    color, coverage = np.zeros((part_height, 2048, 3), "f4"), np.zeros((part_height, 2048), "f4")
    for (x, y), (c, a) in zip(part_places, parts.values()):
        h, w = a.shape
        # A ring's colour follows from its coverage, as on the sheet of rings.
        if c is None:
            c = np.array((150, 180, 255), "f4") + np.array((105, 75, 0), "f4") * smooth(0.8, 1.0, a)[..., None]
        color[y:y + h, x:x + w], coverage[y:y + h, x:x + w] = spread(c, a), a
    pictures["parts"] = (color, coverage)

    lines = ["// Generated by tools/oot3d/ui_menu/art/paint_menu_art.py; do not edit.", '#include "oot3d_menu_pages.h"', "",
             "namespace Oot3dNativeGame::Menu::PageData {", "namespace {"]
    table, total = [], 0
    for name, (c, a) in pictures.items():
        if a is not None and c is not None and name != "parts":
            c = spread(c, a)
        blobs = {"Color": jpeg(c, 91 if name.startswith("page") else 84) if c is not None else b"", "Coverage": png(a) if a is not None else b""}
        for kind, data in blobs.items():
            total += len(data)
            print(f"{name} {kind}: {len(data)}")
            if data:
                lines.append(f"constexpr unsigned char k_{name}_{kind}[] = {{")
                lines += ["    " + ",".join(map(str, data[i:i + 32])) + "," for i in range(0, len(data), 32)]
                lines.append("};")
        table.append(f'    {{"triaevum/menu/{name}", ' + ", ".join(f"k_{name}_{kind}" if data else "{}" for kind, data in blobs.items()) + "},")
        if arguments.preview:
            arguments.preview.mkdir(parents=True, exist_ok=True)
            shown = np.zeros((*(a if c is None else c).shape[:2], 3), "f4") + 90
            shown = over(shown, c if c is not None else (255, 255, 255), a if a is not None else np.ones(shown.shape[:2], "f4"))
            Image.fromarray(np.clip(shown, 0, 255).astype("u1")).save(arguments.preview / f"{name}.png")
    lines += ["} // namespace", "", "const std::array<Picture, kPictures> kAll{{", *table, "}};", "} // namespace Oot3dNativeGame::Menu::PageData"]
    (HERE.parent / "oot3d_menu_page_data.cpp").write_text("\n".join(lines) + "\n", encoding="utf-8", newline="\n")

    def cell(x, y, w, h):
        return f"{{{x}, {y}, {w}, {h}}}"

    out = ["#pragma once", "", "// Generated by tools/oot3d/ui_menu/art/paint_menu_art.py; do not edit.",
           "// The places of the painted slots in dp, and of the pieces on their sheets in texels.", "",
           '#include "oot3d_menu_art.h"', "", "#include <array>", "", "namespace Oot3dNativeGame::Menu {", "",
           "struct PageSlot {", "    float X, Y, Width, Height;", "    MenuArtCell Gold; // on the gold sheet, kGoldMargin around the slot",
           "    MenuArtCell Ring; // on the ring sheet, kRingMargin around it", "};", "",
           f"inline constexpr float kPageTexelsPerDp = {W}.0F / 1920.0F;", "inline constexpr float kGoldMargin = 8.0F, kRingMargin = %d.0F;" % RING,
           f"inline constexpr float kGoldSheetWidth = 1024.0F, kGoldSheetHeight = {gold_height}.0F;",
           f"inline constexpr float kRingSheetWidth = 2048.0F, kRingSheetHeight = {ring_height}.0F;",
           f"inline constexpr float kPartSheetWidth = 2048.0F, kPartSheetHeight = {part_height}.0F;",
           f"inline constexpr float kHeaderHeight = {HEADER}.0F / kPageTexelsPerDp;", ""]
    for name, rows in layout:
        out.append(f"inline constexpr std::array<PageSlot, {len(rows)}> k{"".join(word.capitalize() for word in name.split("_"))}Slots{{{{")
        for x, y, w, h, gold, index in rows:
            g = golds[gold] if gold is not None else None
            r = rings[index]
            places = cell(*gold_places[gold], g.shape[1], g.shape[0]) if g is not None else "{}"
            out.append(f"    {{{x * 0.75}F, {y * 0.75}F, {w * 0.75}F, {h * 0.75}F, {places}, {cell(*ring_places[index], r.shape[1], r.shape[0])}}},")
        out.append("}};")
    out.append("")
    for (name, (_, a)), place in zip(parts.items(), part_places):
        out.append(f"inline constexpr MenuArtCell kPart{name}{cell(*place, a.shape[1], a.shape[0])};")
    out += ["", "} // namespace Oot3dNativeGame::Menu"]
    (HERE.parent / "oot3d_menu_page_layout.h").write_text("\n".join(out) + "\n", encoding="utf-8", newline="\n")
    launcher(parts)
    print("bytes", total)


if __name__ == "__main__":
    main()
