# Case

A yellow front shell, a black back shell, a knob and a hidden spacer for the screen. The outside is 55.6 × 103.8 × 28 mm. The parts were printed in PLA with a 0.4 mm nozzle.

![The parts in order](pictures/case-exploded.png)

## Files

| File in `print/` | Colour | Notes |
| --- | --- | --- |
| `1-front-shell-YELLOW.stl` | yellow | Prints face down. |
| `2-back-shell-BLACK.stl` | black | Prints back down. |
| `3-knobs-BLACK-three-fits.stl` | black | Three knobs, tops down. Keep the one that fits. |
| `4-screen-spacer-BLACK.stl` | black | Hidden. Holds the screen up against the front. |
| `front-and-knobs-two-colour-H2D.3mf` | yellow and black | Optional. A Bambu Studio project for the two-nozzle H2D: the front shell, and the three knobs with a flush yellow pointer. |

`step/fidget-case.step` is the whole case in place, for any CAD program. `step/knobs-two-colour.step` has the three knobs with their pointers as separate bodies, for other multi-colour printers.

## Print

1. The files are already turned the right way. Do not rotate or scale them.
2. PLA, 0.4 mm nozzle, 0.20 mm layers, 4 wall loops, supports off.
3. Make two prints: the yellow front, then the three black files together.
4. The slicer may warn about floating regions on the shells. Those are the dial well, the nut pocket and the USB-C opening. They bridge without supports.

As a rough guide, the front takes about 50 minutes and 22 g of filament, the back about 21 g and the three knobs about 8 g.

**Two colours on a Bambu H2D.** Open the `.3mf` as a project instead of files 1 and 3. Load yellow PLA as filament 1 and black PLA as filament 2, on separate nozzles. The project assumes a textured PEI plate and two 0.4 mm nozzles. It takes about 1 h 40 min, 25 g of yellow and 10 g of black. Print the back shell and the spacer separately.

## After printing

Two holes are closed by a paper-thin skin so that they print cleanly. Push each one out with a small screwdriver:

1. the dial hole in the round well of the front shell
2. the screw hole inside the hex pocket of the back shell

Then press the two empty shells together once, before any electronics go in. They should click shut when pressed along the long sides, and stay shut.

## Knob

The knob is a push fit on the dial's D-shaped shaft, and how tight it comes out depends on the printer and the filament. The dots moulded under the skirt tell the three apart.

| Dots | Round bore | Fit |
| --- | --- | --- |
| 3 | 6.65 mm | loosest, try it first |
| 2 | 6.45 mm | |
| 1 | 6.25 mm | tightest |

Line up the flat in the hole with the flat on the shaft and push with light finger pressure. Start with three dots and go tighter only if the knob comes off too easily. Stop if it binds: the dial should still turn, click and spring back.

## Assembly

![Inside of the back shell](pictures/back-shell-inside.png)

1. Lay the front shell face down.
2. Put the screen face down into its frame, wires toward the keys.
3. Put the spacer on the screen: its four cups go over the four gold standoffs, cross bars toward the keys. The cups are shallow, so a dab of hot glue at two opposite cups keeps the spacer on while you work.
4. Fold the wires flat and lower the board onto the four pegs. The keycaps and the dial go through their openings.
5. Lay the battery in its bay in the back shell with its wires at the end nearest the screen. The plug and the spare wire lie over the battery or between the battery and the XIAO. Stick the antenna flat on the floor of the shell or on the board.
6. Plug in the battery. Nothing may sit on the four posts or on the rim. Press the back shell on, one long side at a time, until each catch clicks.
7. Hold the ring in the corner gap, push the M4 screw through from the front and drop the nut into the hex pocket. It sits 3 mm down. Tighten until snug, no further.
8. Press the knob on.

**To open it again:** remove the screw, then twist a coin in the slot at the bottom edge. Lift the board straight up, not at an angle: the pegs are a close fit in its holes and can snap.

## How the snap works

The front shell's lip drops into a step in the back shell. On each long side the lip carries three short catches. Where they are, the back shell's wall is only 0.86 mm thick, so it springs outwards, and a small nose at its rim hooks over each catch. Springy catches keep their grip when a print comes out a tenth of a millimetre off, which rigid ones did not: the first version of this case popped open.

## Change it

The case is one CadQuery script. Every dimension is a named number near the top.

```
pip install cadquery==2.8.0 matplotlib shapely
python cad/fidget_case.py     # writes print/*.stl and step/*.step
python cad/check_fit.py       # tests the parts against stand-ins for the real components
```

`check_fit.py` places simple models of the board, keys, dial, battery, screw and USB plug where they sit, and reports anything that collides. To include the screen maker's own 3D model, download it from Waveshare's page for the 1.69" LCD module and save it as `datasheets/waveshare-1.69-lcd-module.stp`. The check cannot predict shrinkage, flex, wire routing or friction, so try the empty shells before fitting the electronics.

The dimensions the model is built on, and where each one comes from, are in [PART-DIMENSIONS.md](PART-DIMENSIONS.md).
