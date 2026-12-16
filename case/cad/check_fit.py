"""Fit check: stand-ins for the real parts (board file, maker drawings, caliper readings) are placed
where they sit in the case, and every printed part is tested against every one of them.
Run:  python check_fit.py     (prints CLASH lines, then the clearances that matter)

The screen is checked against Waveshare's own 3D model if you put it at
../datasheets/waveshare-1.69-lcd-module.stp (from the "1.69inch LCD Module" page of Waveshare's wiki).
Without that file the screen check is skipped."""
import os
import cadquery as cq
import fidget_case as C
from fidget_case import prism, cyl

HERE = os.path.dirname(os.path.abspath(__file__))
SCREEN_STEP = os.path.join(HERE, "..", "datasheets", "waveshare-1.69-lcd-module.stp")


def board():
    pts = [(-25, -46), (-25, 41), (-16, 41), (-16, 48), (23, 48), (25, 46), (25, -46), (23, -48), (-23, -48)]
    s = cq.Workplane("XY").polyline(pts).close().extrude(1.6).translate((0, 0, -1.6))
    for cx, cy in ((23, 46), (23, -46), (-23, -46)):
        s = s.union(cyl(cx, cy, 4.0, -1.6, 0))
    for hx, hy in C.HOLES:
        s = s.cut(cyl(hx, hy, 2.2, -2, 1))
    return s


def keycap(x, y, top):            # 18.3 square skirt, 12.5 square top, 7.5 tall
    return cq.Workplane("XY").rect(18.3, 18.3).workplane(offset=7.5).rect(12.5, 12.5).loft().translate((x, y, top - 7.5))


def screen():                     # the maker's model: lit-area centre at its origin, glass front at z = 1.56
    return cq.importers.importStep(SCREEN_STEP).translate((C.ACT[0], C.ACT[1], C.GLASS_Z - 1.56))


def both(f):
    return f(*C.KEYS[0]).union(f(*C.KEYS[1]))


dx, dy = C.DIAL
pin_z1 = C.Z_FRONT - C.HEAD_SINK
REAL = {
    "main board": board(),
    "screen plug + wires": prism(-7.4, 7.4, C.ACT[1] - 12.5, C.ACT[1] - 3.3, C.GLASS_Z - 6.9, C.GLASS_Z - 3.5),
    "key switches": both(lambda x, y: prism(x - 7.8, x + 7.8, y - 7.8, y + 7.8, 0, 6.6).union(prism(x - 7, x + 7, y - 7, y + 7, 6.6, 11.6))),
    "keycaps released": both(lambda x, y: keycap(x, y, C.KEYCAP_UP)),
    "keycaps pressed": both(lambda x, y: keycap(x, y, C.KEYCAP_DOWN)),
    "dial body": prism(dx - 6.8, dx + 6.8, dy - 7.6, dy + 7.6, 0, 7.6),
    "dial threads": cyl(dx, dy, 6.64, 7.0, C.DIAL_THREAD_TOP),
    "dial shaft": cyl(dx, dy, 6.0, C.DIAL_THREAD_TOP, C.DIAL_THREAD_TOP + 1.1).union(
        cyl(dx, dy, C.SHAFT_D, C.DIAL_THREAD_TOP + 1.1, C.DIAL_SHAFT_TIP).cut(
            prism(dx - 4, dx + 4, dy + C.SHAFT_FLAT - C.SHAFT_D / 2, dy + 4, C.DIAL_SHAFT_TIP - 7, 30))),
    "XIAO pin tails (front)": prism(-8.4, -6.8, 29.2, 45.8, 0, 3.3).union(prism(6.8, 8.4, 29.2, 45.8, 0, 3.3)),
    "solder joints (front)": prism(-22.9, -17.1, 9.5, 19, 0, 2.0).union(prism(-1.2, 1.2, 23.2, 28.2, 0, 2.0)).union(prism(-10, 10, -0.2, 2.2, 0, 2.5)),
    "XIAO + USB-C": prism(-8.9, 8.9, 27.0, 48.0, -6.3, -1.6).union(prism(-4.5, 4.5, 41.5, C.USB_TIP_Y, -8.44, -5.1)),
    "USB cable plug": prism(-6.2, 6.2, C.USB_TIP_Y + 0.6, 70, C.USB_Z - 3.3, C.USB_Z + 3.3, 0).edges("|Y").fillet(3.0),
    "solder tails (back)": prism(-22, 22, -45, -3, -3.7, -1.6).cut(prism(-30, -18.5, -50, -41.5, -5, 0)).cut(prism(18.5, 30, -50, -41.5, -5, 0)),
    "battery": prism(-14.5, 14.5, -42.0, -6.0, C.Z_BACK + C.FLOOR + 0.2, C.Z_BACK + C.FLOOR + 0.2 + 4.75),
    "antenna sticker": prism(-18.8, 21.1, -3.0, 17.0, C.Z_BACK + C.FLOOR, C.Z_BACK + C.FLOOR + 0.3),
    "M4 screw": cyl(*C.PIN, 3.77, pin_z1 - C.M4_LEN, pin_z1 - 2.3).union(
        C.cone(*C.PIN, 3.77, 7.65, pin_z1 - 2.33, pin_z1 - 0.33)).union(cyl(*C.PIN, 7.65, pin_z1 - 0.33, pin_z1)),
    "M4 nut": cq.Workplane("XY").polygon(6, 6.64 / 0.8660254).extrude(3.02).translate((C.PIN[0], C.PIN[1], C.Z_BACK + C.NUT_POCKET - 3.02)),
}
if os.path.exists(SCREEN_STEP):
    REAL["screen module (maker's 3D model)"] = screen()
else:
    print("screen module check skipped: no maker's 3D model in ../datasheets (see the top of this file)")


def vol(a, b):
    # A failed intersection is an unknown fit, so a CAD error is allowed to stop the check.
    return sum(s.Volume() for s in a.intersect(b).solids().vals())


def main():
    parts, clashes = C.PARTS, 0
    front, back = parts["front-shell"], parts["back-shell"]
    for pn, pw in parts.items():                                       # printed parts against the real ones
        for rn, rw in REAL.items():
            v = vol(pw, rw)
            if v > 0.02:
                clashes += 1
                print(f"CLASH  {pn}  x  {rn}: {v:.2f} mm3")
    names = list(parts)
    for i, a in enumerate(names):                                      # printed parts against each other
        for b in names[i + 1:]:
            v = vol(parts[a], parts[b])
            if {a, b} == {"front-shell", "back-shell"}:
                # The six noses are drawn pushed into the front's catches on purpose: they spring out when
                # the case shuts. Everything else on the back shell must stay clear of the front.
                print(f"snap preload (intended): the six noses overlap the front's catches by {v:.2f} mm3")
                v = vol(front, C.BACK_BODY)
            if v > 0.02:
                clashes += 1
                print(f"CLASH  {a}  x  {b}: {v:.2f} mm3")
    zones = front.intersect(back).solids().vals()                      # one contact per catch, nothing else
    tongue = C.TONGUE_FACE
    for side, spans in C.CATCHES.items():
        for lo, hi in spans:
            if not any(side * z.Center().x > tongue - 0.2 and lo < z.Center().y < hi for z in zones):
                clashes += 1
                print(f"MISSING catch on side {side} at y {lo}..{hi}")
    if len(zones) != 6:
        clashes += 1
        print(f"CLASH  expected 6 contacts between the shells, found {len(zones)}")
    for n in C.KNOB_FITS:                                              # every knob fit, seated and pressed
        seated = C.make_knob(n).translate((0, 0, C.DIAL_SHAFT_TIP - C.BORE_END))
        down = seated.translate((0, 0, -0.6))                          # dial pressed in; the shaft moves with the knob
        gap = down.val().distance(front.val())
        if vol(seated, REAL["dial shaft"]) > 1e-5 or vol(down, REAL["dial threads"]) > 1e-5 or gap < 0.4:
            clashes += 1
            print(f"CLASH  knob {n} binds on the dial or touches the well")
        else:
            print(f"knob {n}: free on the modelled shaft, {gap:.2f} mm from the well when pressed")
    print("\nRESULT:", "no clashes" if not clashes else f"{clashes} problem(s)")
    print(f"case outside: {C.X1 - C.X0:.1f} x {C.Y1 - C.Y0:.1f} x {C.Z_FRONT - C.Z_BACK:.1f} mm")
    print(f"keycap above the front face: {C.KEYCAP_UP - C.Z_FRONT:.2f} released, {C.KEYCAP_DOWN - C.Z_FRONT:.2f} pressed")
    print(f"keycap gap in its opening: {(C.KEY_OPEN - 18.3) / 2:.2f} per side")
    print(f"knob top above the front face: {C.KZ1 - C.Z_FRONT:.2f}; knob skirt to well floor: {C.KZ0 - C.WELL_FLOOR_TOP:.2f} (dial travel ~0.5)")
    print(f"screen stack: panel underside {C.GLASS_Z:.2f} - {C.SCREEN_STACK} = standoff ends at {C.GLASS_Z - C.SCREEN_STACK:.2f}; cup floor at {C.CUP_FLOOR:.2f}")
    print(f"keyring screw: head {C.HEAD_SINK} below the front, tip at {pin_z1 - C.M4_LEN:.2f}, back face at {C.Z_BACK:.2f}")
    print(f"battery to the solder tails above it: {-3.7 - (C.Z_BACK + C.FLOOR + 0.2 + 4.75):.2f}")
    print(f"USB-C socket outer face {-8.44} vs inside of the back {C.Z_BACK + C.FLOOR:.2f}")
    if clashes:
        raise SystemExit(1)


if __name__ == "__main__":
    main()
