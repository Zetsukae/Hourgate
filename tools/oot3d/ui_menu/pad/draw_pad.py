"""draw_pad.py OUT.png CROSS_ABOVE(0|1): the pause menu's controller, a line
drawing of TriAevum's own in one weight. Millimetres from the middle of the
pad; oot3d_menu_pad_art.h has the places of its parts."""
import sys

import numpy as np
from PIL import Image

WIDTH, HEIGHT, SCALE, FINE = 940, 660, 5.6, 3  # 2 texels a dp, 2.8 dp a mm
FILL, LINE, WEIGHT = (0x32, 0x23, 0x17), (0xE8, 0xDC, 0xC2), 1.0
UPPER, LOWER = (43.0, 15.0), (21.0, -8.0)


def circle(x, y, cx, cy, r):
    return np.hypot(x - cx, y - cy) - r


def box(x, y, cx, cy, hx, hy, r):
    qx, qy = np.abs(x - cx) - (hx - r), np.abs(y - cy) - (hy - r)
    return np.hypot(np.maximum(qx, 0), np.maximum(qy, 0)) + np.minimum(np.maximum(qx, qy), 0) - r


def taper(x, y, a, b, start, end):
    """Two circles and the straight sides that touch both."""
    length = np.hypot(b[0] - a[0], b[1] - a[1])
    ux, uy = (b[0] - a[0]) / length, (b[1] - a[1]) / length
    along, aside = (x - a[0]) * ux + (y - a[1]) * uy, np.abs((x - a[0]) * uy - (y - a[1]) * ux)
    sine = (start - end) / length
    cosine = np.sqrt(1 - sine * sine)
    place = along * cosine - aside * sine
    side = along * sine + aside * cosine - start
    return np.where(place < 0, np.hypot(along, aside) - start,
                    np.where(place > length * cosine, np.hypot(along - length, aside) - end, side))


def draw(cross_above):
    k = SCALE * FINE
    columns, rows = np.arange(WIDTH * FINE) + 0.5, np.arange(HEIGHT * FINE) + 0.5
    x, y = np.meshgrid((columns - WIDTH * FINE / 2) / k, (HEIGHT * FINE / 2 - rows) / k - 1.0)
    side = np.abs(x)
    color, alpha = np.empty((*x.shape, 3)), np.zeros(x.shape)
    color[:] = LINE

    def outlined(distance):
        color[distance < 0] = LINE
        alpha[distance < 0] = 1
        color[distance < -WEIGHT] = FILL

    # The middle and a grip on each side, with a round arch between them.
    middle, grip = box(x, y, 0, 7.5, 50, 32.5, 6), taper(side, y, (44, 15), (60, -40), 25, 14.5)
    soft = 24 * np.clip(-y / 12, 0, 1) * np.clip((60 - side) / 12, 0, 1) + 1e-3
    share = np.maximum(soft - np.abs(middle - grip), 0) / soft
    body = np.minimum(middle, grip) - share * share * soft / 4
    # Trigger and shoulder look out from behind the body, along its curve.
    for near, far, first, last in ((-6, 11.0, 32, 54), (-6, 5.5, 23, 63)):
        half = (far - near) / 2
        across, out = np.abs(side - (first + last) / 2) - (last - first) / 2 + 4, np.abs(body - near - half) - half + 4
        piece = np.hypot(np.maximum(across, 0), np.maximum(out, 0)) + np.minimum(np.maximum(across, out), 0) - 4
        outlined(np.where(y > 20, piece, 9))
    outlined(body)

    left_upper, left_lower = (-UPPER[0], UPPER[1]), (-LOWER[0], LOWER[1])
    stick, cross = (left_lower, left_upper) if cross_above else (left_upper, left_lower)
    for at in (stick, LOWER):
        outlined(circle(x, y, *at, 12))
        outlined(circle(x, y, *at, 8))
    outlined(np.minimum(box(x, y, *cross, 4.2, 11.5, 1.2), box(x, y, *cross, 11.5, 4.2, 1.2)))
    for dx, dy in ((0, 10), (-10, 0), (10, 0), (0, -10)):
        outlined(circle(x, y, UPPER[0] + dx, UPPER[1] + dy, 5.3))
    outlined(circle(side, y, 13, 17, 2.9))
    outlined(circle(x, y, 0, 27, 4.6))

    pixels = np.dstack([color, alpha * 255]).astype(np.uint8)
    return Image.fromarray(pixels, "RGBA").resize((WIDTH, HEIGHT), Image.BOX)


if __name__ == "__main__":
    draw(sys.argv[2] == "1").save(sys.argv[1], optimize=True)
