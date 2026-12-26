# SPDX-License-Identifier: GPL-3.0-or-later
# Theremin 53 - single source for the window geometry, logical pixels, origin top left
W, H, SCALE = 1100, 720, 2
CASE = (84, 128, 976, 574)
SCOPE = (226, 326, 92)            # centre, glass radius
FIELD = (366, 222, 648, 204)      # chart plate
PRESET = (470, 162, 250, 28)
PREV, NEXT, SAVE = (440, 162, 26, 28), (724, 162, 26, 28), (756, 162, 58, 28)
HELP = (1000, 163, 26, 26)
PLATE = (104, 442, 936, 236)
COL1, COL2, GAP = 71, 62, 14
X0 = 116
Y1, Y2 = 498, 614                 # knob rows
KNOB_R = 20
SPRITE = 64
FRAMES, GRID = 64, 8
SWEEP0, SWEEP = -150.0, 300.0     # degrees clockwise from 12 o'clock
ROW1 = [("Hand", ["low_note", "range", "glide", "snap", None]), ("Vibrato", ["vib_rate", "vib_depth"]),
        ("Envelope", ["attack", "release"]), ("Filter", ["cutoff", "resonance"]), ("Out", ["output"])]
ROW2 = [("Tone", ["wave", "voice", "sub", "drive"]), ("Laboratory", ["noise", "drift", "beat", "drone"]),
        ("Delay", ["del_time", "del_fb", "del_mix"]), ("Reverb", ["rev_size", "rev_tone", "rev_mix"])]

def columns():
    knobs, groups = {}, []
    for row, col, y in ((ROW1, COL1, Y1), (ROW2, COL2, Y2)):
        x = X0
        for title, ids in row:
            for i, k in enumerate(ids):
                if k: knobs[k] = (x + col * (i + 0.5), y)
                else: groups_key = (x + col * (i + 0.5), y)
            groups.append((title, x, y - 42, col * len(ids)))
            x += col * len(ids) + GAP
    kx, ky = groups_key
    return knobs, groups, (kx - 33, ky - 25, 66, 22), (kx - 33, ky + 3, 66, 22)
KNOBS, GROUPS, KEY_WIN, SCALE_WIN = columns()
def _g(t): return next(g for g in GROUPS if g[0] == t)
TOGGLES = {  # centre of each switch
    "filter_on": (_g("Filter")[1] + 14, _g("Filter")[2]),
    "delay_on": (_g("Delay")[1] + 14, _g("Delay")[2]),
    "delay_sync": (_g("Delay")[1] + _g("Delay")[3] - 50, _g("Delay")[2]),
    "reverb_on": (_g("Reverb")[1] + 14, _g("Reverb")[2]),
    "midi_vol": (850, 176),
}
TOGGLE_SPRITE = 32
GLOW = (300, 0, 340, 140)         # part of the picture that is stored a second time with hot tubes
TUBES = [348, 420, 492, 564]
