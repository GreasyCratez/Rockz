"""Rockz face geometry, shared by the painter (face_paint.py) and the 3D bake (render_pedal.py). No dependencies.

Face units: 340 wide x 640 tall, origin top left, laid out from the reference photo (briefs/Rockz-ref, never shipped):
the upright two-footswitch amp-in-a-box, seen straight down (0.4331 face units per photo pixel).
Model space (Blender): inches, x to the right, y to the back (top of the pedal), z up, origin under the box's centre.
"""
FW, FH = 340, 640
PED_W = 2.50                         # inches across
PED_L = PED_W * FH / FW              # 4.71 long
PED_H = 1.45                         # box height
UNIT = PED_W / FW                    # inches per face unit

KNOBS = {"Boost": (80, 58), "Vol": (260, 58), "Tone": (80, 210), "Drive": (260, 210)}
KNOB_R = 34                          # face units (the cap's widest radius)
FS = {"Boost On": (75, 443), "Rock": (265, 443)}      # the two footswitches
LEDS = {"Boost On": (148, 388), "Rock": (192, 388)}   # a green jewel and a red jewel under the head
JACK_V = 308                         # the side jacks, face units from the top

# the printed blocks (face units): the top cabinet and its feet, the head, the lower cabinet and the strip under it
EDGE = 15                            # mint border round the print
CAB_A = (EDGE, 10, FW - EDGE, 236)
GRILLE_A = (EDGE + 7, 18, FW - EDGE - 7, 204)
HEAD = (EDGE, 251, FW - EDGE, 375)
CAB_C = (EDGE, 385, FW - EDGE, 634)
GRILLE_C = (EDGE + 7, 392, FW - EDGE - 7, 590)
REC_A = (170.0, 112.0, 78.0)         # the record behind each cloth: cx, cy, radius
REC_C = (170.0, 491.0, 60.0)
# script labels (centres)
LABEL_POS = {"Boost": (80, 111), "Vol": (260, 109), "Tone": (80, 144), "Drive": (260, 143),
             "Boost On": (82, 521), "Rock": (262, 521)}


def model_xy(u, v):
    """Face units -> model x, y."""
    return (u - FW / 2.0) * UNIT, (FH / 2.0 - v) * UNIT
