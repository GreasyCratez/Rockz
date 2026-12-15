"""The Rockz face print (0.2.0): the flat artwork that is laid on the 3D box by tools/render_pedal.py.

    python tools/face_paint.py            writes tools/chassis/face.png (the texture) and face_small.png (a look)

A little amp stack printed on mint enamel, after the real pedal's layout (briefs/Rockz-ref, never shipped):
a speaker cabinet in basket-weave cloth (the four knobs stand on it), an amp head in black tolex with a script name
and a brass control strip, and a second cabinet under the two footswitches.

Our one idea: the speakers behind the cloth are records. Each cabinet shows one through the weave (groove sheen, track
gaps, a brass-coloured label, a spindle hole). The name is our own hand-drawn script (strokes below, no font), and the
Greasy.wtf mark stands in white on the strip where a maker's block letters stand.
Everything is drawn from code with fixed seeds. Nothing is traced or copied. MIT, (c) 2026 GreasyCratez.
"""
import math
import os
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import face_geom as G  # noqa: E402
import gc_mark  # noqa: E402

K = 5                                                # texture pixels per face unit
FONT_SCRIPT = os.path.join(HERE, "fonts", "SedgwickAve-Regular.ttf")
FONT_SEMI = os.path.join(HERE, "fonts", "BarlowSemiCondensed-SemiBold.ttf")

MINT = (84, 180, 160)                                # the enamel (the 3D box uses the same colour)
GOLD = (200, 164, 90)
GOLD_DK = (104, 80, 36)
GOLD_HI = (236, 208, 140)
WHITE = (250, 248, 240)
TOLEX = (9.0, 10.0, 16.0)


# ----------------------------------------------------------------------------------------------------------------------
# small helpers
# ----------------------------------------------------------------------------------------------------------------------
def smooth(e0, e1, x):
    t = np.clip((x - e0) / (e1 - e0), 0.0, 1.0)
    return t * t * (3.0 - 2.0 * t)


def rgba_img(arr, mask):
    a = np.dstack([np.clip(arr, 0, 255), np.clip(mask, 0, 1) * 255.0]).astype(np.uint8)
    return Image.fromarray(a, "RGBA")


def round_mask(w, h, r):
    m = Image.new("L", (w, h), 0)
    ImageDraw.Draw(m).rounded_rectangle([0, 0, w - 1, h - 1], radius=r, fill=255)
    return np.asarray(m, np.float32) / 255.0


def blur_f(a, sigma):
    rad = max(1, int(math.ceil(sigma * 3)))
    ker = np.exp(-0.5 * (np.arange(-rad, rad + 1) / sigma) ** 2).astype(np.float32)
    ker /= ker.sum()
    out = a.astype(np.float32)
    for axis in (0, 1):
        pad = [(0, 0), (0, 0)]
        pad[axis] = (rad, rad)
        src = np.pad(out, pad, mode="edge")
        acc = np.zeros_like(out)
        n = out.shape[axis]
        for i, kv in enumerate(ker):
            acc += kv * (src[i:i + n, :] if axis == 0 else src[:, i:i + n])
        out = acc
    return out


def diffuse(hm, amb=0.5):
    gy, gx = np.gradient(hm.astype(np.float32))
    inv = 1.0 / np.sqrt(gx * gx + gy * gy + 1.0)
    nx, ny, nz = -gx * inv, -gy * inv, inv
    lx, ly, lz = -0.42, -0.60, 0.68
    dif = np.clip(nx * lx + ny * ly + nz * lz, 0.0, None)
    return (amb + (1.0 - amb) * dif) / (amb + (1.0 - amb) * lz)


def value_noise(w, h, cell, rng):
    small = rng.random((h // cell + 3, w // cell + 3)).astype(np.float32)
    im = Image.fromarray((small * 255).astype(np.uint8), "L").resize((w + 2 * cell, h + 2 * cell), Image.BICUBIC)
    return np.asarray(im.crop((cell, cell, cell + w, cell + h)), np.float32) / 255.0


def font(path, size):
    return ImageFont.truetype(path, int(round(size)))


def piping(d, box, radius, width=1.5):
    """A gold piping bead: a dark line just below and right, the gold line, a thin light line on its upper edge."""
    x0, y0, x1, y1 = [v * K for v in box]
    r = radius * K
    w = max(2, int(round(width * K)))
    o = 0.8 * K
    d.rounded_rectangle([x0 + o, y0 + o, x1 + o, y1 + o], radius=r, outline=GOLD_DK + (255,), width=w)
    d.rounded_rectangle([x0, y0, x1, y1], radius=r, outline=GOLD + (255,), width=w)
    d.rounded_rectangle([x0, y0, x1, y1], radius=r, outline=GOLD_HI + (150,), width=max(1, w // 3))


# ----------------------------------------------------------------------------------------------------------------------
# tolex: the black blocks
# ----------------------------------------------------------------------------------------------------------------------
def tolex(lay, box, radius, seed):
    x0, y0, x1, y1 = [int(round(v * K)) for v in box]
    w, h = x1 - x0, y1 - y0
    rng = np.random.default_rng(seed)
    n = blur_f(rng.random((h, w)).astype(np.float32) - 0.5, 0.55 * K)
    n2 = blur_f(rng.random((h, w)).astype(np.float32) - 0.5, 0.22 * K)
    hm = (n * 9.0 + n2 * 2.5) * K
    sh = diffuse(hm, 0.55)
    col = np.array(TOLEX, np.float32)[None, None, :] * (0.55 + 0.75 * sh[..., None])
    col += np.clip(sh - 1.05, 0, None)[..., None] * 30.0            # the pebble tops catch a little light
    lay.alpha_composite(rgba_img(col, round_mask(w, h, int(radius * K))), (x0, y0))


# ----------------------------------------------------------------------------------------------------------------------
# the cloth, and the record behind it
# ----------------------------------------------------------------------------------------------------------------------
def record(xx, yy, rec, label=(150.0, 118.0, 58.0)):
    """What stands behind the cloth: vinyl with its two sheen wedges, groove texture, three track gaps, a label."""
    cx, cy, R = rec[0] * K, rec[1] * K, rec[2] * K
    dx, dy = xx - cx, yy - cy
    r = np.hypot(dx, dy)
    th = np.arctan2(dy, dx)
    t = r / R
    inside = np.clip((R - r) / K + 0.5, 0.0, 1.0)
    sheen = np.abs(np.cos(th - math.radians(-52.0))) ** 9
    sheen2 = np.abs(np.cos(th - math.radians(38.0))) ** 22 * 0.35
    groove = 0.5 + 0.5 * np.sin(r / K * 2.9)
    lum = 13.0 + 62.0 * (sheen + sheen2) * (0.55 + 0.45 * groove) + 8.0 * groove
    for gap in (0.52, 0.70, 0.86):                                   # the silent gaps between tracks
        lum += 18.0 * np.exp(-((t - gap) / 0.010) ** 2)
    lum += 50.0 * np.exp(-((t - 0.985) / 0.012) ** 2)                # the rim bead
    col = lum[..., None] * np.array([0.92, 0.96, 1.12], np.float32)
    lab = np.clip((0.33 * R - r) / K + 0.5, 0.0, 1.0)
    lcol = np.array(label, np.float32)[None, None, :] * (0.62 + 0.30 * sheen[..., None])
    ring = np.exp(-((t - 0.25) / 0.012) ** 2) + np.exp(-((t - 0.305) / 0.008) ** 2)
    lcol = lcol * (1.0 - 0.45 * np.clip(ring, 0, 1)[..., None])
    col = col * (1 - lab[..., None]) + lcol * lab[..., None]
    hole = np.clip((0.035 * R - r) / K + 0.5, 0.0, 1.0)
    col = col * (1 - hole[..., None]) + 6.0 * hole[..., None]
    return col, inside


def grille(lay, box, rec, seed, top_col, low_col):
    """Basket-weave cloth: pairs of pale threads in a brick pattern, dark gaps between, and the record seen through."""
    x0, y0, x1, y1 = [int(round(v * K)) for v in box]
    w, h = x1 - x0, y1 - y0
    rng = np.random.default_rng(seed)
    yy, xx = np.mgrid[0:h, 0:w].astype(np.float32)
    px, py = 15.0 * K, 7.6 * K                     # one weave repeat (two cells wide), one row
    row = np.floor(yy / py)
    fv = yy / py - row
    u = xx / px + 0.5 * (row % 2)
    cell = np.floor(u)
    fu = u - cell
    dash_len = 0.56
    end = np.minimum(fu, dash_len - fu) * px
    along = np.clip(end / (0.9 * K) + 0.5, 0.0, 1.0)
    line = np.maximum(np.exp(-((fv - 0.30) * py / (0.70 * K)) ** 2), np.exp(-((fv - 0.68) * py / (0.70 * K)) ** 2))
    thread = np.clip(line * 1.25, 0, 1) * along
    warp = np.maximum(np.exp(-(((fu - 0.66) * px) / (0.42 * K)) ** 2), np.exp(-(((fu - 0.90) * px) / (0.42 * K)) ** 2))
    warp *= 0.30 * (np.abs(fv - 0.5) < 0.42)
    jit = rng.random((int(h / py) + 3, int(w / px) + 4)).astype(np.float32)
    jv = jit[np.clip(row.astype(int), 0, jit.shape[0] - 1), np.clip(cell.astype(int) + 1, 0, jit.shape[1] - 1)]
    thread *= 0.74 + 0.26 * jv
    thread *= 0.90 + 0.10 * np.sin(xx / K * 5.1 + row * 1.7)
    alpha = np.clip(thread + warp, 0.0, 1.0)
    v = (yy / h)[..., None]
    tcol = np.array(top_col, np.float32) * (1 - v) + np.array(low_col, np.float32) * v
    base = np.zeros((h, w, 3), np.float32) + np.array([8.0, 9.0, 17.0], np.float32)
    rcol, rin = record(xx + x0, yy + y0, rec)
    back = base * (1 - rin[..., None]) + rcol * rin[..., None]
    back *= 1.0
    glow = np.clip((rcol.mean(-1) - 30.0) / 70.0, 0, 1) * rin
    tcol = tcol * (1.0 + 0.08 * glow[..., None])
    col = back * (1 - alpha[..., None]) + tcol * alpha[..., None]
    col *= 1.0
    ed = np.minimum(np.minimum(xx, w - xx), np.minimum(yy, h - yy)) / K
    col *= (0.50 + 0.50 * smooth(0.0, 9.0, ed))[..., None]
    col *= (1.0 - 0.10 * smooth(0.3, 1.0, yy / h))[..., None]
    lay.alpha_composite(rgba_img(col, round_mask(w, h, int(7 * K))), (x0, y0))


# ----------------------------------------------------------------------------------------------------------------------
# script: our own letters, drawn as pen strokes (y up, baseline 0, x-height 1, ascender about 1.95)
# ----------------------------------------------------------------------------------------------------------------------
NAME_STROKES = [
    [(0.08, 0.52), (0.02, 0.22), (0.20, 0.02), (0.42, 0.12), (0.55, 0.60), (0.60, 1.30), (0.58, 1.88)],
    [(0.30, 1.66), (0.60, 1.94), (1.04, 1.99), (1.36, 1.74), (1.31, 1.32), (0.99, 1.09), (0.66, 1.02),
     (0.92, 0.84), (1.17, 0.34), (1.42, 0.04), (1.68, 0.16), (1.82, 0.44)],
    [(2.28, 0.80), (2.04, 1.00), (1.80, 0.80), (1.72, 0.40), (1.92, 0.06), (2.22, 0.08), (2.44, 0.45), (2.32, 0.84),
     (2.10, 0.98), (2.34, 0.90), (2.62, 0.96), (2.84, 0.86)],
    [(3.30, 0.70), (3.12, 0.98), (2.86, 0.86), (2.72, 0.45), (2.90, 0.07), (3.20, 0.06), (3.42, 0.30), (3.60, 0.80)],
    [(3.60, 0.80), (3.80, 1.50), (3.84, 1.90), (3.68, 1.96), (3.60, 1.60), (3.60, 0.80), (3.60, 0.02)],
    [(3.62, 0.42), (3.84, 0.90), (4.08, 1.02), (4.16, 0.80), (3.94, 0.58), (3.68, 0.50), (3.96, 0.40), (4.14, 0.10),
     (4.32, 0.05), (4.44, 0.18)],
    [(4.62, 0.84), (4.86, 0.99), (5.26, 0.95), (5.26, 0.95), (4.68, 0.09), (4.68, 0.09), (4.98, 0.15), (5.34, 0.04)],
    [(5.34, 0.04), (5.70, 0.02), (5.84, -0.14), (5.50, -0.30), (4.20, -0.35), (2.60, -0.31), (1.40, -0.26)],
]
NAME_W = 5.90
SHEAR = 0.16
STRETCH = 1.34


def spline(pts, per=14):
    p = [pts[0]] + list(pts) + [pts[-1]]
    out = []
    for i in range(1, len(p) - 2):
        p0, p1, p2, p3 = [np.array(q, np.float32) for q in p[i - 1:i + 3]]
        for j in range(per):
            t = j / per
            out.append(0.5 * ((2 * p1) + (-p0 + p2) * t + (2 * p0 - 5 * p1 + 4 * p2 - p3) * t * t
                              + (-p0 + 3 * p1 - 3 * p2 + p3) * t ** 3))
    out.append(np.array(pts[-1], np.float32))
    return out


def pen(d, pts, width, fill, taper=False):
    n = len(pts)
    for i, (x, y) in enumerate(pts):
        w = width
        if taper:
            w = width * (1.0 - 0.72 * (i / (n - 1)) ** 1.6)
        d.ellipse([x - w / 2, y - w / 2, x + w / 2, y + w / 2], fill=fill)


def script_name(lay, cx, base_y, unit, width, fill=WHITE):
    """The word, centred on cx, baseline at base_y, one unit = the x-height in face units."""
    d = ImageDraw.Draw(lay)
    ox = cx - (NAME_W * 0.5 + SHEAR * 0.5) * unit * STRETCH
    last = len(NAME_STROKES) - 1
    for si, st in enumerate(NAME_STROKES):
        dense = []
        for q in spline(st, per=40):
            dense.append(((ox + (q[0] + SHEAR * q[1]) * unit * STRETCH) * K, (base_y - q[1] * unit) * K))
        pen(d, dense, width * K, fill + (255,), taper=(si == last))


def label(lay, xy, word, size, bubble=False):
    """Script labels in the hand of the face: white, or (the boost ones) black letters in a white bubble."""
    fnt = font(FONT_SCRIPT, size * K)
    x, y = xy[0] * K, xy[1] * K
    pad = Image.new("RGBA", lay.size, (0, 0, 0, 0))
    ImageDraw.Draw(pad).text((x, y), word, font=fnt, fill=(6, 7, 12, 255), anchor="mm", stroke_width=int(4.0 * K),
                             stroke_fill=(6, 7, 12, 255))
    lay.alpha_composite(pad.filter(ImageFilter.GaussianBlur(2.2 * K)))
    d = ImageDraw.Draw(lay)
    if bubble:
        d.text((x, y), word, font=fnt, fill=WHITE + (255,), anchor="mm", stroke_width=int(3.0 * K), stroke_fill=WHITE + (255,))
        d.text((x, y), word, font=fnt, fill=(10, 10, 14, 255), anchor="mm", stroke_width=int(0.35 * K), stroke_fill=(10, 10, 14, 255))
    else:
        d.text((x, y), word, font=fnt, fill=WHITE + (255,), anchor="mm", stroke_width=int(round(0.6 * K)), stroke_fill=WHITE + (255,))


# ----------------------------------------------------------------------------------------------------------------------
# the head
# ----------------------------------------------------------------------------------------------------------------------
def brass_strip(lay, box):
    """The head's control strip: a brass plate with rounded top corners, tiny dials, a pilot light and jacks."""
    x0, y0, x1, y1 = [int(round(v * K)) for v in box]
    w, h = x1 - x0, y1 - y0
    xx = np.linspace(0, 1, w, dtype=np.float32)[None, :]
    yy = np.linspace(0, 1, h, dtype=np.float32)[:, None]
    lum = 0.74 + 0.30 * np.exp(-((xx - 0.42) / 0.26) ** 2) - 0.16 * yy
    rng = np.random.default_rng(5)
    lum = lum + (rng.random((1, w)).astype(np.float32) - 0.5) * 0.05 + (rng.random((h, 1)).astype(np.float32) - 0.5) * 0.05
    col = lum[..., None] * np.array([214.0, 176.0, 92.0], np.float32)
    m = Image.new("L", (w, h), 0)
    ImageDraw.Draw(m).rounded_rectangle([0, 0, w - 1, h + 9 * K], radius=int(9 * K), fill=255)
    lay.alpha_composite(rgba_img(col, np.asarray(m, np.float32) / 255.0), (x0, y0))
    d = ImageDraw.Draw(lay)
    cy = (y0 + y1) / 2.0 + 0.5 * K
    ink = (38, 26, 12, 255)

    def jack(x, y, r=2.6):
        d.ellipse([x - r * K, y - r * K, x + r * K, y + r * K], fill=(226, 226, 220, 255), outline=ink, width=max(1, int(0.6 * K)))
        d.ellipse([x - 1.0 * K, y - 1.0 * K, x + 1.0 * K, y + 1.0 * K], fill=(20, 16, 12, 255))

    xs = x0 + 16 * K
    jack(xs, cy)
    jack(xs + 9 * K, cy)
    d.rectangle([xs + 16 * K, cy - 2.2 * K, xs + 20.4 * K, cy + 2.2 * K], fill=(226, 44, 36, 255))     # the pilot light
    for i, a in enumerate((-40, 20, 75, -110, 140, 0)):
        x = x0 + (0.235 + 0.092 * i) * w
        r = 4.3 * K
        d.ellipse([x - r, cy - r, x + r, cy + r], fill=(246, 226, 150, 255), outline=ink, width=max(1, int(0.9 * K)))
        t = math.radians(a)
        d.line([(x, cy), (x + math.sin(t) * r * 0.9, cy - math.cos(t) * r * 0.9)], fill=ink, width=max(1, int(0.9 * K)))
    xr = x1 - 24 * K
    for jx in (0, 9):
        for jy in (-4.6, 4.6):
            jack(xr + jx * K, cy + jy * K, 2.3)


def head(lay):
    tolex(lay, G.HEAD, 9, seed=21)
    d = ImageDraw.Draw(lay)
    hx0, hy0, hx1, hy1 = G.HEAD
    piping(d, (hx0 + 5, hy0 + 5, hx1 - 5, hy1 - 5), 6, width=1.2)
    yl = hy0 + 82                                                    # the fine gold line under the name
    d.line([((hx0 + 5) * K, yl * K), ((hx1 - 5) * K, yl * K)], fill=GOLD + (255,), width=max(1, int(1.1 * K)))
    brass_strip(lay, (hx0 + 40, yl + 6, hx1 - 40, hy1 - 8))
    fnt = font(FONT_SEMI, 16 * K)                                    # OUT and IN, stacked beside the name
    for word, x in (("OUT", hx0 + 17), ("IN", hx1 - 17)):
        n = len(word)
        for i, ch in enumerate(word):
            y = hy0 + 46 + (i - (n - 1) / 2.0) * 15.5
            d.text((x * K, y * K), ch, font=fnt, fill=(206, 170, 96, 255), anchor="mm")
    script_name(lay, 0.5 * G.FW, hy0 + 66, 24.0, 6.6)
    sg = font(FONT_SCRIPT, 16 * K)                                   # our initials where the painter signs
    d.text(((hx1 - 44) * K, (yl - 11) * K), "gc", font=sg, fill=WHITE + (235,), anchor="mm")


def handle_and_feet(lay):
    """Drawn on the mint between the blocks: the head's strap handle, and the rubber feet of the cabinet and head."""
    d = ImageDraw.Draw(lay)
    ink = (10, 11, 15, 255)
    hy = G.HEAD[1]
    pts = []
    for i in range(61):
        t = i / 60.0
        pts.append(((125 + 90 * t) * K, (hy - 1.5 - 8.0 * math.sin(math.pi * t) ** 0.8) * K))
    d.line(pts, fill=ink, width=int(3.2 * K), joint="curve")
    for xc, sgn in ((125, -1), (215, 1)):
        d.rounded_rectangle([(xc - 9) * K, (hy - 5.2) * K, (xc + 9) * K, (hy + 0.5) * K], radius=2 * K, fill=(170, 128, 80, 255),
                            outline=ink, width=max(1, int(0.9 * K)))
        d.ellipse([(xc + sgn * 4 - 1.2) * K, (hy - 3.6) * K, (xc + sgn * 4 + 1.2) * K, (hy - 1.2) * K], fill=ink)
    for (y0, y1) in ((G.CAB_A[3] - 3, G.HEAD[1] - 3), (G.HEAD[3] - 3, G.CAB_C[1] + 2)):
        for xc in (42, 298):
            d.rounded_rectangle([(xc - 27) * K, y0 * K, (xc + 27) * K, y1 * K], radius=3.5 * K, fill=ink)


# ----------------------------------------------------------------------------------------------------------------------
def paint():
    """The whole top face as an RGB image, FW*K x FH*K."""
    w, h = G.FW * K, G.FH * K
    rng = np.random.default_rng(3)
    ground = np.zeros((h, w, 3), np.float32) + np.array(MINT, np.float32)
    ground *= (0.975 + 0.05 * value_noise(w, h, 40 * K, rng))[..., None]
    lay = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    handle_and_feet(lay)
    tolex(lay, G.CAB_A, 11, seed=11)
    tolex(lay, G.CAB_C, 11, seed=12)
    grille(lay, G.GRILLE_A, G.REC_A, 3, (240, 218, 180), (176, 176, 204))
    grille(lay, G.GRILLE_C, G.REC_C, 4, (228, 210, 178), (180, 178, 196))
    d = ImageDraw.Draw(lay)
    for gb in (G.GRILLE_A, G.GRILLE_C):
        piping(d, gb, 7)
    head(lay)
    # labels: under the top knobs, above the bottom knobs, under the footswitches, as the pedal has them
    for key, word in (("Boost", "Boost"), ("Vol", "Volume"), ("Tone", "Tone"), ("Drive", "Drive"),
                      ("Boost On", "Boost"), ("Rock", "Rock")):
        label(lay, G.LABEL_POS[key], word, 25, bubble=(key in ("Boost", "Boost On")))
    mw = 108
    gc_mark.stamp(lay, int((G.FW - mw) / 2 * K), int((612 - mw / gc_mark.ASPECT / 2) * K), int(mw * K), (246, 246, 240))
    out = Image.fromarray(np.clip(ground, 0, 255).astype(np.uint8), "RGB").convert("RGBA")
    out.alpha_composite(lay)
    return out.convert("RGB")


if __name__ == "__main__":
    out_dir = os.path.join(HERE, "chassis")
    os.makedirs(out_dir, exist_ok=True)
    im = paint()
    im.save(os.path.join(out_dir, "face.png"), optimize=True)
    im.resize((G.FW * 2, G.FH * 2), Image.LANCZOS).save(os.path.join(out_dir, "face_small.png"))
    print("face_paint: %dx%d -> %s" % (im.width, im.height, os.path.join(out_dir, "face.png")))
