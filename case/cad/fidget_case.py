"""Fidget case: yellow front shell, black back shell, knob and a hidden screen spacer.

Coordinates (mm): origin at the main board's centre, x right, y up (USB-C end),
z out of the front. The board's front surface is z = 0 and its back is z = -1.6.
Run:  python fidget_case.py     -> writes ../print/*.stl and ../step/*.step
Numbers marked (measured) are caliper readings from the assembled board.
"""
import math
import os
import cadquery as cq

HERE = os.path.dirname(os.path.abspath(__file__))
PRINT_DIR = os.path.join(HERE, "..", "print")
STEP_DIR = os.path.join(HERE, "..", "step")
FONT = os.path.join(HERE, "Fredoka-SemiBold.ttf")

FRONT_TEXT = "Fidget"            # sunk into the front, above the screen
BACK_TEXT = "Made in Ithaca"     # sunk into the back

# ------------------------------------------------------------------ the real parts
PCB_T = 1.6
HOLES = [(22.0, 22.0), (-21.8, 0.5), (-21.5, -44.5), (21.5, -44.5)]   # 2.2 mm holes in the board
KEYS = [(-12.7, -11.5), (12.7, -11.5)]
DIAL = (0.0, -36.5)
DIAL_THREAD_TOP = 11.30      # (measured) 12.90 from the board's back
DIAL_SHAFT_TIP = 21.67       # (measured) 23.27 from the board's back, not pressed
SHAFT_D, SHAFT_FLAT = 5.86, 4.32   # (measured) full diameter, and across the flat
KEYCAP_UP, KEYCAP_DOWN = 19.31, 14.72   # (measured) keycap top, released / pressed
USB_TIP_Y = 49.87            # (measured) board bottom edge to USB-C tip = 97.87
USB_Z = -6.81                # centre of the USB-C socket; its outer face is 8.44 from the board front (measured)
SCREEN_STACK = 5.97          # (measured) glass to the ends of the gold standoffs

# ------------------------------------------------------------------ case envelope
WALL = 2.4
X0, X1 = -25.4 - WALL, 25.4 + WALL            # 0.4 mm around the 50 mm board
Y0, Y1 = -48.5 - WALL, 50.5 + WALL            # 0.5 below the board, 0.6 past the USB-C tip
CR = 6.0                                      # outside corner radius
Z_FRONT = 12.0                                # front face
PANEL = 2.0                                   # front panel thickness
GLASS_Z = Z_FRONT - PANEL                     # the screen glass sits against the panel's underside
Z_BACK = -16.0                                # back face; leaves room for the battery and its wires
FLOOR = 1.6
SPLIT = -PCB_T                                # the two shells meet at the board's back face
EDGE = 1.2                                    # chamfer on the outer front/back edges

# Lip joint. The front shell's tongue drops into a step in the back shell. Along the long sides the tongue
# carries six short catches. Where they are, the back shell's wall is a thin panel that springs outwards, and
# a nose at its rim hooks over each catch. A springy catch keeps its grip when a print comes out 0.1 mm off.
TONGUE_T, TONGUE_L, LIP_GAP = 1.0, 2.2, 0.2
LIP_GUIDE = 0.10                              # clearance per side on the rigid stretches of the lip
CATCH_Z, CATCH_OUT, CATCH_DRAW = -2.9, 0.50, 0.24   # height on the tongue, reach, pull toward the seam
CATCHES = {-1: [(-38, -24), (-16, -4), (10, 22)],   # y from, to on each long side (left, right), kept clear of
           1: [(-38, -24), (-16, -4), (28, 40)]}    # the stiff spots where the posts tie into the walls
FLEX_T = 0.86                                 # spring panel thickness: two print lines
NOSE_IN = 0.15                                # the nose stands this far inside the tongue's nominal face
FLEX = {-1: [(-44.5, 1.2), (4.8, 33.0)],      # thin stretches of wall (y from, to); full-thickness wall between them
        1: [(-44.5, 1.2), (17.0, 46.5)]}

# screen (Waveshare 1.69" drawing + STEP). ACT = centre of the lit area.
ACT = (0.0, 26.3)
MOD_Y = (-20.8, 18.2)                         # module board edges relative to ACT (it is 31.5 x 39.0)
MOD_HALF_W = 15.75
WIN_W, WIN_H, WIN_R = 27.97 + 0.7, 32.63 + 0.7, 5.35
STANDOFFS = [(sx * 12.15, ACT[1] + dy) for sx in (-1, 1) for dy in (-17.2, 14.6)]

# keyring corner (top-left, where the board has its notch)
PIN = (-22.4, 47.5)
GUARD = (-16.4, 41.4)                         # solid from here outwards (0.4 from the board's notch)
POCKET = (-17.7, 42.7)                        # open pocket from here outwards
EAR_F, EAR_B = 7.0, -6.6                      # pocket runs between these heights
M4_HOLE, M4_HEAD, M4_RIM = 4.4, 7.65, 0.33    # (measured) head 7.65 across, 2.33 tall
M4_LEN = 24.62                                # (measured) an M4 x 25 countersunk screw
HEAD_SINK = 0.15
NUT_AF, NUT_POCKET = 7.1, 6.6                 # (measured) nut 6.64 across flats, 3.02 thick; a standard M4 nut is 7.0.
                                              # 6.6 deep: the nut sits 3 mm down so the screw still reaches through it

BATT = (-14.8, 14.8, -42.4, -5.6)             # battery bay (29 x 36 x 4.75 battery)
LEDS = [(-5.75, 44.2), (5.75, 44.2)]          # the XIAO's two tiny lights, either side of the USB-C

KEY_OPEN, KEY_R = 19.3, 1.6
WELL_D, WELL_FLOOR_TOP, WELL_FLOOR_BOT = 20.0, 9.6, 8.0
KNOB_D = 17.4


# ------------------------------------------------------------------ helpers
def prism(x0, x1, y0, y1, z0, z1, r=0.0):
    s = cq.Workplane("XY").box(x1 - x0, y1 - y0, z1 - z0).translate(((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2))
    return s.edges("|Z").fillet(r) if r > 0 else s


def outline(o, z0, z1):
    """The case outline pulled in by o."""
    return prism(X0 + o, X1 - o, Y0 + o, Y1 - o, z0, z1, CR - o)


def cyl(x, y, d, z0, z1):
    return cq.Workplane("XY").circle(d / 2).extrude(z1 - z0).translate((x, y, z0))


def cone(x, y, d0, d1, z0, z1):
    return cq.Workplane().add(cq.Solid.makeCone(d0 / 2, d1 / 2, z1 - z0, cq.Vector(x, y, z0)))


def ridge(pts, y0, y1):
    """Rib with the (x, z) outline `pts`, running along y (used for the catches and their noses)."""
    return cq.Workplane("XZ").polyline(pts).close().extrude(-(y1 - y0)).translate((0, y0, 0))


TONGUE_FACE = X1 - (WALL - TONGUE_T)          # the tongue's outer face
HOLD_Z = CATCH_Z + 0.4                        # where the 45 degree holding faces meet the tongue


def catch_outline(s):
    """Catch on the tongue's outer face on side s (-1 left, +1 right): a gentle ramp going in and a
    45 degree face holding the case shut. The ramp stays clear of the tongue's very end so the two
    halves line up before they snap."""
    hold = HOLD_Z + CATCH_DRAW
    return [(s * (TONGUE_FACE - 0.05), SPLIT - TONGUE_L + 0.09),
            (s * (TONGUE_FACE + CATCH_OUT), hold - CATCH_OUT),
            (s * (TONGUE_FACE - 0.05), hold + 0.05)]


def nose_outline(s):
    """Nose on the back shell's spring panel on side s. Its lower face holds the catch when the shells are
    shut; its upper edge is chamfered so the tongue and the catch's ramp push it aside."""
    wall, n = X1 - FLEX_T, TONGUE_FACE - NOSE_IN              # panel's inner face, nose's inner face
    hold = lambda x: HOLD_Z + 0.05 - (x - (TONGUE_FACE - 0.05))
    return [(s * (wall + 0.1), hold(wall + 0.1)), (s * n, hold(n)), (s * n, SPLIT - 0.35),
            (s * (n + 0.45), SPLIT), (s * (wall + 0.1), SPLIT)]


def chamfer_at(solid, box, d):
    """Chamfer the edges that lie fully inside box; leave the part alone if the kernel refuses."""
    try:
        return solid.edges(cq.selectors.BoxSelector(box[0], box[1], boundingbox=True)).chamfer(d)
    except Exception as e:
        print("chamfer skipped:", e)
        return solid


def lettering(text, width, depth):
    """Flat solid of the text, centred on the origin, `width` mm wide. Letter outlines are merged first,
    because this font draws its letters from overlapping strokes."""
    from matplotlib.font_manager import FontProperties
    from matplotlib.textpath import TextPath
    from shapely.geometry import Polygon
    from shapely.ops import unary_union
    polys = [Polygon(p) for p in TextPath((0, 0), text, size=10, prop=FontProperties(fname=FONT)).to_polygons() if len(p) >= 4]
    polys = [p.buffer(0) for p in polys]
    # counters (the holes in d, g, e) are the contours that sit wholly inside another contour
    outers, holes = [], []
    for i, p in enumerate(polys):
        (holes if any(j != i and q.contains(p) for j, q in enumerate(polys)) else outers).append(p)
    shape = unary_union(outers).difference(unary_union(holes)) if holes else unary_union(outers)
    x0, y0, x1, y1 = shape.bounds
    k = width / (x1 - x0)
    out = None
    for g in getattr(shape, "geoms", [shape]):
        g = g.simplify(0.02 / k)
        pts = [((x - (x0 + x1) / 2) * k, (y - (y0 + y1) / 2) * k) for x, y in g.exterior.coords[:-1]]
        piece = cq.Workplane("XY").polyline(pts).close().extrude(depth)
        for ring in g.interiors:
            hp = [((x - (x0 + x1) / 2) * k, (y - (y0 + y1) / 2) * k) for x, y in ring.coords[:-1]]
            piece = piece.cut(cq.Workplane("XY").polyline(hp).close().extrude(depth))
        out = piece if out is None else out.union(piece)
    return out


GUARD_BOX = prism(X0 - 5, GUARD[0], GUARD[1], Y1 + 5, -30, 30)
POCKET_BOX = lambda z0, z1: prism(X0 - 5, POCKET[0], POCKET[1], Y1 + 5, z0, z1, 1.5)
LIP_SKIP = prism(X0 - 5, -14.8, 39.8, Y1 + 5, -30, 30).union(prism(-9.6, 9.6, 45, Y1 + 5, -30, 30))
USB_HOLE = (cq.Workplane("XZ").center(0, USB_Z).rect(12.8, 7.2).extrude(-8).translate((0, Y1 - 6, 0))
            .edges("|Y").fillet(3.2))

# ------------------------------------------------------------------ front shell (yellow)
front = outline(0, SPLIT, Z_FRONT).faces(">Z").chamfer(EDGE)
cavity = prism(-25.4, 25.4, -48.5, 50.5, SPLIT - 1, GLASS_Z, 2.4).cut(GUARD_BOX)
front = front.cut(cavity).cut(POCKET_BOX(SPLIT - 1, EAR_F))

# tongue that drops into the back shell
tongue = outline(WALL - TONGUE_T, SPLIT - TONGUE_L, SPLIT).cut(outline(WALL, -30, 30)).cut(LIP_SKIP)
front = front.union(tongue)

# posts down to the board, pegs through its four holes
for hx, hy in HOLES:
    front = front.union(cyl(hx, hy, 5.0, 0.0, GLASS_Z + 0.2))
    front = front.union(prism(min(hx, math.copysign(25.6, hx)), max(hx, math.copysign(25.6, hx)), hy - 1.5, hy + 1.5, 0.0, GLASS_Z + 0.2))
    front = front.union(cyl(hx, hy, 1.8, SPLIT - 2.2, 0.0))

# ribs that locate the screen's own board (31.5 x 39, 0.25 clearance)
ry0, ry1 = ACT[1] + MOD_Y[0] - 0.25, ACT[1] + MOD_Y[1] + 0.25
rx = MOD_HALF_W + 0.25
ribs = prism(-rx - 1.2, rx + 1.2, ry0 - 1.2, ry1 + 1.2, 6.4, GLASS_Z + 0.2, 6.2).cut(prism(-rx, rx, ry0, ry1, 0, 20, 5.0))
ribs = ribs.cut(prism(-10.5, 10.5, ry0 - 3, ry0 + 1.5, 0, 20))          # gap where the 8 wires pass
front = front.union(ribs)

# dial: a well the knob sits down into, with a thin floor around the dial's threads
front = front.union(cyl(*DIAL, WELL_D + 4.8, WELL_FLOOR_BOT, GLASS_Z + 0.2))   # 4.8: blends into the bottom wall instead of just touching it
front = front.cut(cyl(*DIAL, WELL_D, WELL_FLOOR_TOP, Z_FRONT + 1)).cut(cyl(*DIAL, 7.4, 0, Z_FRONT))

# openings: screen window, two keys
win = prism(ACT[0] - WIN_W / 2, ACT[0] + WIN_W / 2, ACT[1] - WIN_H / 2, ACT[1] + WIN_H / 2, GLASS_Z - 1, Z_FRONT + 1, WIN_R)
front = front.cut(win)
for kx, ky in KEYS:
    h = KEY_OPEN / 2
    front = front.cut(prism(kx - h, kx + h, ky - h, ky + h, 0.2, Z_FRONT + 1, KEY_R))

# keyring screw: 4.4 hole, countersink for the M4's flat-topped cone head
front = front.cut(cyl(*PIN, M4_HOLE, 0, Z_FRONT + 1))
rim_z = Z_FRONT - HEAD_SINK - M4_RIM
front = front.cut(cyl(*PIN, M4_HEAD + 0.3, rim_z, Z_FRONT + 1))
front = front.cut(cone(*PIN, M4_HOLE, M4_HEAD + 0.1, rim_z - (M4_HEAD + 0.1 - M4_HOLE) / 2, rim_z))

# soft edges on the front openings (also keeps the first printed layers from pinching them)
f0, f1 = Z_FRONT - 0.01, Z_FRONT + 0.01
front = chamfer_at(front, ((ACT[0] - WIN_W / 2 - .1, ACT[1] - WIN_H / 2 - .1, f0), (ACT[0] + WIN_W / 2 + .1, ACT[1] + WIN_H / 2 + .1, f1)), 0.8)
for kx, ky in KEYS:
    h = KEY_OPEN / 2 + 0.1
    front = chamfer_at(front, ((kx - h, ky - h, f0), (kx + h, ky + h, f1)), 0.4)
front = chamfer_at(front, ((DIAL[0] - 10.1, DIAL[1] - 10.1, f0), (DIAL[0] + 10.1, DIAL[1] + 10.1, f1)), 0.4)

# coin slot at the bottom seam for opening the case again
front = front.cut(prism(-6, 6, Y0 - 1, Y0 + 1.2, SPLIT - 1, SPLIT + 2.0))
front = front.cut(USB_HOLE)

# catches on the tongue, and the name centred over the screen
for s, spans in CATCHES.items():
    for y0, y1 in spans:
        front = front.union(ridge(catch_outline(s), y0, y1))
front = front.cut(lettering(FRONT_TEXT, 18.0, 0.6).translate((ACT[0], 47.9, Z_FRONT - 0.6)))

# The rigid stretches of the lip are a little thicker, so the shells cannot shift sideways.
# The last 0.5 mm keeps its original width as a lead-in, and the spring panels stay clear.
offset = WALL - TONGUE_T
z0 = SPLIT - TONGUE_L + 0.5
guides = outline(offset - LIP_GUIDE, z0, SPLIT).cut(outline(offset + 0.1, z0 - 1, SPLIT + 1)).cut(LIP_SKIP)
for s, spans in FLEX.items():
    for lo, hi in spans:
        guides = guides.cut(prism(*sorted((s * 24, s * 30)), lo - 0.25, hi + 0.25, z0 - 1, SPLIT + 1))
front = front.union(guides)

# ------------------------------------------------------------------ back shell (black)
back = outline(0, Z_BACK, SPLIT).faces("<Z").chamfer(EDGE)
back = back.cut(outline(WALL, Z_BACK + FLOOR, SPLIT + 1).cut(GUARD_BOX))
back = back.cut(POCKET_BOX(EAR_B, SPLIT + 1))

# posts up to the board's back, with sockets for the front shell's pegs
for hx, hy in HOLES:
    post = cyl(hx, hy, 5.5, Z_BACK + FLOOR - 0.1, SPLIT)
    if hy < -40:                              # the two bottom posts tie into the bottom wall; the side walls stay free to flex
        post = post.union(prism(hx - 1.5, hx + 1.5, Y0 + WALL - 0.2, hy, Z_BACK + FLOOR - 0.1, SPLIT))
    back = back.union(post.cut(cyl(hx, hy, 2.4, SPLIT - 2.8, SPLIT + 1)))

# battery bay: low walls on three sides; the lead leaves at the top
b0, b1, c0, c1 = BATT
zf = Z_BACK + FLOOR - 0.1
bay = prism(b0 - 1.2, b1 + 1.2, c0 - 1.2, c1, zf, Z_BACK + FLOOR + 4.0, 1.0).cut(prism(b0, b1, c0, c1 + 5, Z_BACK, 0, 0.6))
bay = bay.cut(prism(-8, 8, c0 - 3, c0 + 1, Z_BACK, 0)).cut(prism(b0 - 3, b1 + 3, -30, -18, Z_BACK, 0))  # finger gaps
back = back.union(bay)

# step that the front shell's tongue drops into (cut last so the posts' webs stay clear of it)
step = outline(WALL - TONGUE_T - LIP_GAP, SPLIT - TONGUE_L - 0.2, SPLIT + 1).cut(outline(WALL, -30, 30)).cut(LIP_SKIP)
back = back.cut(step)
# spring catches: thin the wall where the catches are, then put a nose over each one
for s in (-1, 1):
    for y0, y1 in FLEX[s]:
        back = back.cut(prism(*sorted((s * 25.3, s * (X1 - FLEX_T))), y0, y1, Z_BACK + FLOOR, SPLIT + 1))
BACK_BODY = back                              # (the fit check tests this, without the noses, against the front)
for s in (-1, 1):
    for y0, y1 in CATCHES[s]:
        back = back.union(ridge(nose_outline(s), y0 - 0.5, y1 + 0.5))

# keyring screw hole and a pocket that keeps the nut from turning
back = back.cut(cyl(*PIN, M4_HOLE, Z_BACK - 1, 0))
back = back.cut(cq.Workplane("XY").polygon(6, NUT_AF / math.cos(math.pi / 6)).extrude(NUT_POCKET + 0.01).translate((PIN[0], PIN[1], Z_BACK - 0.01)))
back = back.cut(cq.Workplane("XY").polygon(6, (NUT_AF + 0.6) / math.cos(math.pi / 6)).extrude(0.41).translate((PIN[0], PIN[1], Z_BACK - 0.01)))   # wider mouth, first layers spread

back = back.cut(USB_HOLE)
for lx, ly in LEDS:                           # peep holes over the charge light and the status light
    back = back.cut(cyl(lx, ly, 2.4, Z_BACK - 1, Z_BACK + FLOOR + 1))
back = back.cut(lettering(BACK_TEXT, 38.0, 0.6).rotate((0, 0, 0), (0, 1, 0), 180).translate((0, -24.0, Z_BACK + 0.6)))

# ------------------------------------------------------------------ screen spacer (black, hidden)
# Sits on the board. Its four cups hold the screen's gold standoffs so the glass stays up against the front.
CUP_FLOOR = round(GLASS_Z - SCREEN_STACK, 1) - 0.2    # 3.8: one layer (0.2) of slack so the glass is never squeezed
spacer = None
bits = [prism(sx * 12.15 - 1.5, sx * 12.15 + 1.5, STANDOFFS[0][1], STANDOFFS[1][1], 0, 1.4) for sx in (-1, 1)]
bits += [prism(-12.15, 12.15, y - 1.0, y + 1.0, 0, 1.2) for y in (STANDOFFS[0][1], 20.0)]
bits += [cyl(x, y, 5.6, 0, CUP_FLOOR + 1.4) for x, y in STANDOFFS]
for b in bits:
    spacer = b if spacer is None else spacer.union(b)
for x, y in STANDOFFS:
    spacer = spacer.cut(cyl(x, y, 3.9, CUP_FLOOR, CUP_FLOOR + 2))

# ------------------------------------------------------------------ knob (black)
KZ0 = 10.8                                    # skirt, 1.2 down inside the well
BORE_END = DIAL_SHAFT_TIP + 0.13              # the shaft's tip stops here
KZ1 = BORE_END + 1.6
# The knob is a push fit on the dial's D-shaped shaft, and how tight it comes out depends on the printer.
# So it is printed in three fits. Number of dots under the skirt: (round bore diameter, extra room at the flat).
KNOB_FITS = {1: (6.25, 0.25), 2: (6.45, 0.35), 3: (6.65, 0.45)}
KNOB_LEAD_IN = 0.55                           # flare at the bore's entrance


def make_knob(fit, *, groove=True):
    """One knob. fit = 1 (tightest) to 3 (loosest). groove=False leaves the top solid for a coloured pointer."""
    bore_d, flat_clear = KNOB_FITS[fit]
    x, y = DIAL
    k = cyl(x, y, KNOB_D, KZ0, KZ1).faces(">Z").chamfer(0.8)
    grip = None
    for i in range(28):
        r = prism(-0.55, 0.55, KNOB_D / 2 - 0.3, KNOB_D / 2 + 0.5, KZ0 + 0.6, KZ1 - 1.4).rotate((0, 0, 0), (0, 0, 1), i * 360 / 28)
        grip = r if grip is None else grip.union(r)
    k = k.union(grip.translate((x, y, 0)))
    k = k.cut(cyl(x, y, 13.6, KZ0 - 1, 13.0))                          # room for the threads (and a nut)
    bore = cyl(x, y, bore_d, 12.9, BORE_END)
    bore = bore.union(cone(x, y, bore_d + 2 * (KNOB_LEAD_IN + 0.1), bore_d, 12.9, 13.0 + KNOB_LEAD_IN))
    flat_y = y + (SHAFT_FLAT - SHAFT_D / 2) + flat_clear               # the D flat
    kz = BORE_END - 6.6                                                # the shaft's flat is about 7 long
    key = (cq.Workplane("YZ").polyline([(flat_y, kz + 1.2), (flat_y + 1.2, kz), (y + 4, kz), (y + 4, BORE_END + 1),
                                        (flat_y, BORE_END + 1)]).close().extrude(8).translate((x - 4, 0, 0)))
    k = k.cut(bore.cut(key))                                           # the flat starts with a ramp that turns the knob into line
    for i in range(fit):                                               # fit marks on the skirt's end face
        ang = math.radians(250 + 20 * i)
        k = k.cut(cyl(x + 7.75 * math.cos(ang), y + 7.75 * math.sin(ang), 1.2, KZ0 - 1, KZ0 + 0.6))
    k = k.cut(prism(x - 1.2, x + 1.2, y + 7.3, y + 8.1, KZ0 - 1, KZ0 + 0.6))   # short dash opposite the dots
    if groove:                                                         # pointer groove on top
        k = k.cut(prism(x - 0.6, x + 0.6, y + 3.2, y + 7.4, KZ1 - 0.4, KZ1 + 1))
    return k


def inlaid_knob(fit):
    """The knob as two bodies for a two-colour print: a black body and a flush yellow pointer (four layers)."""
    solid = make_knob(fit, groove=False)
    x, y = DIAL
    pointer = prism(x - 0.8, x + 0.8, y + 2.8, y + 7.0, KZ1 - 0.8, KZ1, 0.4)
    return solid.cut(pointer), pointer


knob = make_knob(2)
PARTS = {"front-shell": front, "back-shell": back, "screen-spacer": spacer, "knob": knob}

# What gets printed. Both shells print with their outside face on the bed, so two holes start over open air
# (the dial hole in the well floor, the screw hole above the nut pocket). A one-layer skin across each lets the
# printer bridge cleanly with no supports; the skins are poked out after printing.
PRINT = dict(PARTS)
PRINT["front-shell"] = front.union(cyl(*DIAL, 7.8, WELL_FLOOR_TOP - 0.2, WELL_FLOOR_TOP))
PRINT["back-shell"] = back.union(cyl(*PIN, M4_HOLE + 0.4, Z_BACK + NUT_POCKET, Z_BACK + NUT_POCKET + 0.2))


def on_bed(wp, y, z, dx=0.0):
    """Turn a part over so the face at height z lies on the bed, centred on y."""
    return wp.translate((0, -y, -z)).rotate((0, 0, 0), (1, 0, 0), 180).translate((dx, 0, 0))


def export_stl(wp, name):
    cq.exporters.export(wp, os.path.join(PRINT_DIR, name + ".stl"), tolerance=0.01, angularTolerance=0.1)
    print(f"print/{name}.stl")


if __name__ == "__main__":
    os.makedirs(PRINT_DIR, exist_ok=True)
    os.makedirs(STEP_DIR, exist_ok=True)
    for name, wp in PRINT.items():
        shape = wp.val()
        bb = shape.BoundingBox()
        print(f"{name}: {bb.xlen:.1f} x {bb.ylen:.1f} x {bb.zlen:.1f} mm  volume {shape.Volume() / 1000:.1f} cm3  "
              f"solids {len(wp.solids().vals())}  valid {shape.isValid()}")

    # print-ready files: already turned the way they print, sitting on the bed (z = 0)
    mid_y = (Y0 + Y1) / 2
    export_stl(on_bed(PRINT["front-shell"], mid_y, Z_FRONT), "1-front-shell-YELLOW")
    export_stl(PRINT["back-shell"].translate((0, -mid_y, -Z_BACK)), "2-back-shell-BLACK")
    sb = spacer.val().BoundingBox()
    export_stl(spacer.translate((0, -(sb.ymin + sb.ymax) / 2, 0)), "4-screen-spacer-BLACK")
    # the knob in its three fits, side by side, tops on the bed: one dot (tightest) on the left
    trio = cq.Compound.makeCompound([on_bed(make_knob(n), DIAL[1], KZ1, (n - 2) * 23.0).val() for n in KNOB_FITS])
    export_stl(cq.Workplane().add(trio), "3-knobs-BLACK-three-fits")

    # STEP files for editing in any CAD program: the whole case in place, and the two-colour knobs
    yellow, black = cq.Color(1.0, 0.81, 0.07), cq.Color(0.09, 0.09, 0.11)
    body, pointer = inlaid_knob(2)
    asm = cq.Assembly(name="fidget-case")
    asm.add(front, name="front-shell", color=yellow)
    asm.add(back, name="back-shell", color=black)
    asm.add(spacer, name="screen-spacer", color=black)
    asm.add(body, name="knob", color=black)
    asm.add(pointer, name="knob-pointer", color=yellow)
    asm.export(os.path.join(STEP_DIR, "fidget-case.step"))
    knobs = cq.Assembly(name="fidget-knobs")
    for n in KNOB_FITS:
        body, pointer = inlaid_knob(n)
        knobs.add(on_bed(body, DIAL[1], KZ1, (n - 2) * 23.0), name=f"knob-{n}", color=black)
        knobs.add(on_bed(pointer, DIAL[1], KZ1, (n - 2) * 23.0), name=f"knob-{n}-pointer", color=yellow)
    knobs.export(os.path.join(STEP_DIR, "knobs-two-colour.step"))
    print("step/fidget-case.step, step/knobs-two-colour.step")
