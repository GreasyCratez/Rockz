"""bent_spec.py - Rockz's BENT page. Four gain stages and a boost, after a bender got to them.

Drawn by tools/bent_board.py. Mint-dark tolex mask, a little amp whose speaker is a record, REV GC-79.
"""

import bent_board as bb

bb.MASKS.setdefault("tolex", dict(sub=(8, 32, 34), pour=(18, 84, 80), hi=(32, 114, 106), hi2=(58, 150, 136),
                                  hatch=(42, 124, 114), panel=(6, 22, 24), line=(236, 240, 224),
                                  dim=(176, 206, 194), edge=(4, 16, 18), bevel=(28, 96, 90)))

_mascot_mask = bb.mascot_mask


def _amp_mask(kind, x, y, s=1.0):
    """An amp head: cabinet, a speaker that is a record, a handle, two jewel lamps."""
    if kind != "amp":
        return _mascot_mask(kind, x, y, s)
    from PIL import Image, ImageDraw
    m = Image.new("L", (bb.W * bb.K, bb.H * bb.K), 0)
    d = ImageDraw.Draw(m)

    def T(px, py):
        return (x + px * s, y + py * s)

    def ell(cx, cy, rx, ry, fill=255):
        ax, ay = T(cx, cy)
        bb._ell(d, ax, ay, rx * s, ry * s, fill)

    d.rounded_rectangle([bb.P(T(20, 40)[0]), bb.P(T(20, 40)[1]), bb.P(T(170, 200)[0]), bb.P(T(170, 200)[1])],
                        radius=bb.P(8 * s), fill=255)
    d.arc([bb.P(T(40, 8)[0]), bb.P(T(40, 8)[1]), bb.P(T(150, 50)[0]), bb.P(T(150, 50)[1])], 200, 340, fill=255, width=bb.PW(6))
    ell(95, 118, 48, 48)
    ell(95, 118, 34, 34, 0)
    ell(95, 118, 22, 22)
    ell(95, 118, 8, 8, 0)
    ell(58, 62, 6, 6, 0)
    ell(132, 62, 6, 6, 0)
    return m, [], []


bb.mascot_mask = _amp_mask

COL_X = (40, 962)
ROW_Y = (44, 186, 328, 470)


def _slot_box(row, col):
    return COL_X[row], ROW_Y[col], bb.SLOT_W, bb.SLOT_H


def _qlink_rects():
    return ["%d %d %d %d" % (x - 6, ROW_Y[0] - 6, bb.SLOT_W + 12, ROW_Y[3] + bb.SLOT_H - ROW_Y[0] + 12) for x in COL_X]


bb.slot_box = _slot_box
bb.qlink_rects = _qlink_rects
bb.SLOT_X = list(COL_X)


def qlink_columns(spec):
    return [[c["param"] for c in spec["top"]], [c["param"] for c in spec["bottom"]]]


LPAD = bb.SLOT_W + 14
RPAD = -14


def lpad(k):
    return (COL_X[0] + LPAD, ROW_Y[k] + bb.SLOT_H + 14)


def rpad(k):
    return (COL_X[1] + RPAD, ROW_Y[k] - 14)


POTS_Y = 78
POTS_X = (460, 560, 660, 760)
Q = ((470, 230), (560, 230), (650, 230), (740, 250))
BOOST = (820, 340)
BATT = (860, 480)


def _fet(d, x, y, label):
    bb.silk_rect(d, (x - 16, y - 14, x + 16, y + 14), r=2)
    bb.silk_text(d, (x - 10, y - 6), label, 11)
    for dx in (-8, 0, 8):
        bb.solder_joint(d, x + dx, y + 22, 3.5)


def parts(d, lyr):
    _ = lyr
    for x, lab in zip(POTS_X, ("BOOST", "VOL", "TONE", "DRIVE")):
        bb.pot(d, x, POTS_Y, 20, "")
        bb.silk_text(d, (x + 24, POTS_Y - 28), lab, 12)
    for (x, y), lab in zip(Q, ("Q1", "Q2", "Q3", "Q4")):
        _fet(d, x, y, lab)
    bb.dip(d, 560, 360, 8, 70, 28, lines=("TONE",))
    bb.silk_text(d, (520, 390), "U1", 12)
    bb.dip(d, BOOST[0], BOOST[1], 8, 64, 28, lines=("BOOST",))
    bb.battery_9v(d, BATT[0], BATT[1], 130, 72)
    bb.silk_text(d, (BATT[0] + 24, BATT[1] - 18), "BT1  9V", 13, bold=True)
    bb.resistor(d, 600, 700, 160)
    bb.film_box(d, 500, 430, 28, 14, "470p")


SPEC = dict(
    mask="tolex",
    title="ROCKZ",
    rev="REV GC-79",
    mascot=("amp", 860, 150, 0.55),
    seed=76,
    top=[
        dict(kind="knob", param="Sag", name="Sag", pad_dx=LPAD, to=(BATT[0] - 30, BATT[1]),
             path=bb.route_hv(lpad(0), (BATT[0] - 30, BATT[1]))),
        dict(kind="knob", param="Bias", name="Bias", pad_dx=LPAD, to=(Q[0][0] - 10, Q[0][1]),
             path=bb.route_hv(lpad(1), (Q[0][0] - 10, Q[0][1]))),
        dict(kind="knob", param="Bright", name="Bright", pad_dx=LPAD, to=(500, 420),
             path=bb.route_hv(lpad(2), (500, 420))),
        dict(kind="knob", param="Scoop", name="Scoop", pad_dx=LPAD, to=(560, 390),
             path=bb.route_hv(lpad(3), (560, 390))),
    ],
    bottom=[
        dict(kind="knob", param="Gate", name="Gate", pad_dx=RPAD, to=(Q[3][0] + 20, Q[3][1]),
             path=bb.route_hv(rpad(0), (Q[3][0] + 20, Q[3][1]))),
        dict(kind="knob", param="Nfb", name="Nfb", pad_dx=RPAD, to=(Q[2][0], Q[2][1] + 30),
             path=bb.route_hv(rpad(1), (Q[2][0], Q[2][1] + 30))),
        dict(kind="seg", param="Voice", name="Voice", options=["Stock", "Hard", "Soft"]),
        dict(kind="toggle", param="Bend", name="BEND"),
    ],
    traces=[
        [(POTS_X[3], POTS_Y + 24), (POTS_X[3], 180), (Q[2][0], 180), (Q[2][0], Q[2][1] - 16)],
        [(Q[0][0], Q[0][1]), (Q[1][0], Q[1][1]), (Q[2][0], Q[2][1])],
        [(Q[2][0], Q[2][1] + 20), (560, 340)],
        [(BOOST[0], BOOST[1] - 16), (BOOST[0], 180), (POTS_X[0], 180), (POTS_X[0], POTS_Y + 22)],
        [(BATT[0] - 66, BATT[1]), (Q[0][0], BATT[1]), (Q[0][0], Q[0][1] + 24)],
    ],
    parts=parts,
    tape=[(Q[1][0], Q[1][1], 40, 14, -6, 76)],
    wires=[
        ((500, 424), (540, 400), (620, 300), (Q[2][0] + 8, Q[2][1] + 8), (240, 190, 50)),
    ],
    leads=[],
    glue=[(500, 448, 16, 8)],
    kapton=[],
    sticker=(700, 500),
    notes=[
        (360, 440, "sag the rail", 18, -4),
        (390, 200, "bias it hot", 18, -3),
        (430, 390, "bright cap", 18, 4),
        (620, 420, "scoop the mids", 18, -3),
        (820, 180, "choke it", 18, 3),
        (760, 280, "feed it back", 18, -4),
        (842, 584, "flip it", 20, -5),
    ],
    arrows=[[(900, 560), (920, 552), (944, 540)]],
    skulls=[(780, 160, 9)],
    stars=[(640, 150)],
    tag=(760, 420),
    legend=(360, 560),
)

PRODUCT = "Rockz"
TABS = ["PEDAL", "BENT"]
ACTIVE = 1
DEMO = {"Sag": (0.2, "20 %"), "Bias": (0.35, "35 %"), "Bright": (0.5, "50 %"), "Scoop": (0.0, "Off"),
        "Gate": (0.0, "Off"), "Nfb": (0.25, "25 %"), "Voice": (1, ""), "Bend": (1, "")}
