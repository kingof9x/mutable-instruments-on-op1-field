"""Draw the braids page's line art and write it as braids_art.h.

    python -I braids/tools/make_art.py [--out braids/braids_art.h] [--pgm art.pgm]

The art is this project's own drawing in the spirit of the paisley printed on the Braids module's panel: three paisleys
(a scalloped lace edge with a ring of dots, two inner outlines with hatching between them, a ring of small circles, a
spiral curl at the tip, a vine with leaves and rosettes inside), a woven band at the top and the bottom of the page, and
a small knot in a square beside the name. It is drawn at four times the screen's resolution with strokes about one
pixel wide, then each screen pixel is lit when at least 7 of its 16 sub-pixels are covered (as a browser's canvas,
drawing the same strokes anti-aliased, would light it at an alpha above 100 of 255).

Output: the 480 x 224 page as 1 bit a pixel (13,440 bytes, the leftmost pixel in bit 7), each row's first and last byte
holding a lit pixel, and the 18 x 18 knot. The page paints them with op1f_paint_mask in the Field's own greys.
"""
import argparse
import math
import os

W, H, SS = 480, 224, 4
HERE = os.path.dirname(os.path.abspath(__file__))


class Raster:
    def __init__(self, w, h):
        self.w, self.h = w, h
        self.sw, self.sh = w * SS, h * SS
        self.cells = bytearray(self.sw * self.sh)

    def disc(self, x, y, r):                       # x, y, r in screen pixels
        cx, cy, rr = x * SS, y * SS, r * SS
        x0, x1 = max(0, int(math.floor(cx - rr))), min(self.sw - 1, int(math.ceil(cx + rr)))
        y0, y1 = max(0, int(math.floor(cy - rr))), min(self.sh - 1, int(math.ceil(cy + rr)))
        r2 = rr * rr
        for sy in range(y0, y1 + 1):
            dy = sy + 0.5 - cy
            row = sy * self.sw
            for sx in range(x0, x1 + 1):
                dx = sx + 0.5 - cx
                if dx * dx + dy * dy <= r2:
                    self.cells[row + sx] = 1

    def stroke(self, points, width):               # a polyline in screen pixels
        r = width / 2
        for (ax, ay), (bx, by) in zip(points, points[1:]):
            n = max(1, int(math.hypot(bx - ax, by - ay) / 0.12))
            for i in range(n + 1):
                t = i / n
                self.disc(ax + (bx - ax) * t, ay + (by - ay) * t, r)

    def bits(self):
        out = []
        for y in range(self.h):
            row = []
            for x in range(self.w):
                count = 0
                for sy in range(SS):
                    base = (y * SS + sy) * self.sw + x * SS
                    count += sum(self.cells[base:base + SS])
                row.append(1 if count >= 7 else 0)
            out.append(row)
        return out


def cubic(p0, p1, p2, p3, t):
    m = 1 - t
    return (m * m * m * p0[0] + 3 * m * m * t * p1[0] + 3 * m * t * t * p2[0] + t * t * t * p3[0],
            m * m * m * p0[1] + 3 * m * m * t * p1[1] + 3 * m * t * t * p2[1] + t * t * t * p3[1])


def quad(p0, p1, p2, t):
    m = 1 - t
    return (m * m * p0[0] + 2 * m * t * p1[0] + t * t * p2[0], m * m * p0[1] + 2 * m * t * p1[1] + t * t * p2[1])


# The paisley's outline (its own units, about 170 wide and 210 tall), a closed path of five cubic curves.
OUTLINE = [((6, -112), (40, -100), (84, -58), (82, 4)), ((82, 4), (80, 62), (40, 98), (-6, 98)),
           ((-6, 98), (-54, 98), (-86, 62), (-84, 14)), ((-84, 14), (-82, -36), (-50, -64), (-20, -88)),
           ((-20, -88), (-8, -98), (0, -106), (6, -112))]
CENTRE = (0.0, 10.0)


def outline_points():
    pts = []
    for seg in OUTLINE:
        for i in range(400):
            pts.append(cubic(*seg, i / 400))
    pts.append(pts[0])
    return pts


PTS = outline_points()
CUM = [0.0]
for (ax, ay), (bx, by) in zip(PTS, PTS[1:]):
    CUM.append(CUM[-1] + math.hypot(bx - ax, by - ay))
LENGTH = CUM[-1]


def at_length(l):
    l %= LENGTH
    lo, hi = 0, len(CUM) - 1
    while hi - lo > 1:
        mid = (lo + hi) // 2
        if CUM[mid] <= l:
            lo = mid
        else:
            hi = mid
    span = CUM[hi] - CUM[lo] or 1
    t = (l - CUM[lo]) / span
    (ax, ay), (bx, by) = PTS[lo], PTS[hi]
    return ax + (bx - ax) * t, ay + (by - ay) * t


def outward(l):
    a, b, p = at_length(l - 1), at_length(l + 1), at_length(l)
    nx, ny = -(b[1] - a[1]), b[0] - a[0]
    m = math.hypot(nx, ny) or 1
    nx, ny = nx / m, ny / m
    if (p[0] - CENTRE[0]) * nx + (p[1] - CENTRE[1]) * ny < 0:
        nx, ny = -nx, -ny
    return p, nx, ny


def toward_centre(p, k):
    return CENTRE[0] + (p[0] - CENTRE[0]) * k, CENTRE[1] + (p[1] - CENTRE[1]) * k


def circle_points(cx, cy, r, a0=0.0, a1=2 * math.pi, n=None):
    n = n or max(12, int(abs(a1 - a0) * r * 3))
    return [(cx + math.cos(a0 + (a1 - a0) * i / n) * r, cy + math.sin(a0 + (a1 - a0) * i / n) * r) for i in range(n + 1)]


def ellipse_points(cx, cy, rx, ry, rot):
    c, s = math.cos(rot), math.sin(rot)
    out = []
    for i in range(49):
        a = 2 * math.pi * i / 48
        x, y = math.cos(a) * rx, math.sin(a) * ry
        out.append((cx + x * c - y * s, cy + x * s + y * c))
    return out


def paisley(r, x, y, sc, rot_degrees, pen=0.95):
    c, s = math.cos(math.radians(rot_degrees)), math.sin(math.radians(rot_degrees))

    def tf(p):
        return x + sc * (c * p[0] - s * p[1]), y + sc * (s * p[0] + c * p[1])

    def line(points):
        r.stroke([tf(p) for p in points], pen)

    def dot(p, radius):
        q = tf(p)
        r.disc(q[0], q[1], radius * sc)

    line(PTS)                                                     # the outline
    l = 0.0
    while l < LENGTH:                                             # the scalloped lace edge
        p, nx, ny = outward(l)
        a = math.atan2(ny, nx)
        line(circle_points(p[0] + nx * 1.2, p[1] + ny * 1.2, 5, a - math.pi / 2, a + math.pi / 2))
        l += 10
    l = 5.0
    while l < LENGTH:                                             # the ring of dots outside it
        p, nx, ny = outward(l)
        dot((p[0] + nx * 11, p[1] + ny * 11), 0.9)
        l += 10
    line([toward_centre(p, 0.86) for p in PTS])                   # two inner outlines
    line([toward_centre(p, 0.72) for p in PTS])
    l = 0.0
    while l < LENGTH:                                             # hatching between the outline and the first
        p = at_length(l)
        line([toward_centre(p, 0.97), toward_centre(p, 0.89)])
        l += 4.2
    l = 0.0
    while l < LENGTH:                                             # a ring of small circles
        q = toward_centre(at_length(l), 0.79)
        line(circle_points(q[0], q[1], 1.6, n=16))
        l += 7
    spiral = []                                                   # the curl at the tip
    for i in range(201):
        t = i / 200
        a, rad = t * math.pi * 3.4, 16 * (1 - t * 0.85)
        spiral.append((22 + math.cos(a + math.pi) * rad, -100 + math.sin(a + math.pi) * rad * 0.9))
    line(spiral)
    vine = ((-8, 78), (-40, 40), (30, 0), (-6, -60))              # the vine and its leaves
    line([cubic(*vine, i / 120) for i in range(121)])
    for i in range(1, 9):
        bx, by = cubic(*vine, i / 9)
        a = (-0.6 if i % 2 else 0.6) + (math.pi if i % 2 else 0)
        ca, sa = math.cos(a), math.sin(a)
        size = 11

        def leaf(p):
            return bx + p[0] * ca - p[1] * sa, by + p[0] * sa + p[1] * ca
        line([leaf(quad((0, 0), (size * 0.5, -size * 0.35), (size, 0), t / 30)) for t in range(31)])
        line([leaf(quad((size, 0), (size * 0.5, size * 0.35), (0, 0), t / 30)) for t in range(31)])
        line([leaf((0, 0)), leaf((size * 0.8, 0))])
    for (rx, ry, rr, n) in ((6, 32, 24, 10), (-44, 40, 11, 8), (38, -8, 10, 8), (-26, -36, 9, 7), (40, 56, 10, 8),
                            (-30, 72, 7, 6)):                    # the rosettes
        for k in range(n):
            a = k / n * 2 * math.pi
            line(ellipse_points(rx + math.cos(a) * rr * 0.58, ry + math.sin(a) * rr * 0.58, rr * 0.42, rr * 0.2, a))
        line(circle_points(rx, ry, rr * 0.22))
        dot((rx, ry), rr * 0.06 + 0.4)


def band(r, y, h):
    r.stroke([(16, y - 2), (464, y - 2)], 1)
    r.stroke([(16, y + h + 2), (464, y + h + 2)], 1)
    x = 16
    while x < 464:
        r.stroke([(x, y), (x + h, y + h)], 1)
        r.stroke([(x + h, y), (x, y + h)], 1)
        x += h


def knot():
    r = Raster(18, 18)
    o, s = 1, 16
    sq = lambda a, b: [(o + a, o + a), (o + b, o + a), (o + b, o + b), (o + a, o + b), (o + a, o + a)]
    r.stroke(sq(0, s), 1.2)
    r.stroke(sq(2.5, s - 2.5), 1.2)
    r.stroke([cubic((o + 4, o + s - 4), (o + s * 0.2, o + s * 0.2), (o + s * 0.8, o + s * 0.2), (o + s - 4, o + s - 4), t / 60) for t in range(61)], 1.2)
    r.stroke([cubic((o + 4, o + 4), (o + s * 0.2, o + s * 0.8), (o + s * 0.8, o + s * 0.8), (o + s - 4, o + 4), t / 60) for t in range(61)], 1.2)
    return r.bits()


def pack_rows(bits, wide_bytes):
    rows = []
    for row in bits:
        data = []
        for b in range(wide_bytes):
            v = 0
            for k in range(8):
                x = b * 8 + k
                if x < len(row) and row[x]:
                    v |= 0x80 >> k
            data.append(v)
        rows.append(data)
    return rows


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--out", default=os.path.join(os.path.dirname(HERE), "braids_art.h"))
    ap.add_argument("--pgm", help="also write the page's art as a PGM picture, to look at")
    args = ap.parse_args(argv)
    page = Raster(W, H)
    paisley(page, 74, 150, 1.05, 28)
    paisley(page, 418, 62, 0.85, 208)
    paisley(page, 250, 214, 0.32, 95)
    band(page, 8, 8)
    band(page, 206, 8)
    art = page.bits()
    rows = pack_rows(art, W // 8)
    spans = []
    for data in rows:
        lit = [i for i, v in enumerate(data) if v]
        spans.append((lit[0], lit[-1]) if lit else (1, 0))
    knot_rows = pack_rows(knot(), 3)
    lit = sum(sum(r) for r in art)
    out = ["// GENERATED by braids/tools/make_art.py; do not edit by hand.",
           "// The page's line art: this project's own drawing after the paisley printed on the Braids module's panel.",
           "// 480 x 224, 1 bit a pixel, the leftmost pixel in bit 7; %d pixels lit." % lit,
           "#pragma once", "",
           "enum { ART_WIDE = 480, ART_TALL = 224, ART_ROW_BYTES = 60, KNOT_SIZE = 18, KNOT_ROW_BYTES = 3 };", "",
           "// Each row's first and last byte holding a lit pixel (first > last: an empty row).",
           "static const unsigned char kArtSpan[ART_TALL][2] = {"]
    for i in range(0, H, 8):
        out.append("    " + " ".join("{%d, %d}," % s for s in spans[i:i + 8]))
    out.append("};")
    out.append("")
    out.append("static const unsigned char kArt[ART_TALL * ART_ROW_BYTES] = {")
    for data in rows:
        out.append("    " + ",".join("0x%02x" % v for v in data) + ",")
    out.append("};")
    out.append("")
    out.append("// The knot beside the name, 18 x 18.")
    out.append("static const unsigned char kKnot[KNOT_SIZE * KNOT_ROW_BYTES] = {")
    for data in knot_rows:
        out.append("    " + ",".join("0x%02x" % v for v in data) + ",")
    out.append("};")
    with open(args.out, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(out) + "\n")
    print("wrote %s: %d of %d pixels lit" % (args.out, lit, W * H))
    if args.pgm:
        with open(args.pgm, "wb") as f:
            f.write(b"P5 %d %d 255\n" % (W, H))
            f.write(bytes(255 if v else 0 for row in art for v in row))
        print("wrote %s" % args.pgm)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
