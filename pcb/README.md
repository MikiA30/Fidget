# Main board, rev B

A 2-layer, 50 × 96 mm board designed in KiCad 7 (also opens in KiCad 8 and 9). Every part is through-hole, and there are no resistors or capacitors to fit. The design check passes with 0 errors.

![Front and back](board-preview.png)

## What is on it

| Side | Part |
| --- | --- |
| Front | Key A and Key B, 25.4 mm apart |
| Front | Dial (EC11 encoder), bottom centre |
| Front | J1: 8 holes for the display wires (3V3, GND, DIN, CLK, CS, DC, RST, BL) |
| Back | XIAO ESP32-S3 Plus on pin headers, USB-C at the top edge |
| Back | J2: battery cable (+ red, − black) |
| Back | SW3: optional slide switch, or a wire link |
| Back | J3: wire to the XIAO's BAT+ pad |
| Edges | 4 holes, 2.2 mm. The case's pegs go through them. |

**Battery path:** battery → J2 → SW3 → J3 → XIAO BAT+ pad. Battery minus reaches the XIAO through the ground pin.

## Pin map

| Signal | XIAO pad | GPIO |
| --- | --- | --- |
| Dial A | D0 | 1 |
| Dial B | D1 | 2 |
| Display RST | D2 | 3 |
| Dial press | D3 | 4 |
| Key A | D4 | 5 |
| Key B | D5 | 6 |
| Display CS | D6 | 43 |
| Display DC | D7 | 44 |
| Display CLK | D8 | 7 |
| Display BL | D9 | 8 |
| Display DIN | D10 | 9 |

## Files

| File | What it is |
| --- | --- |
| `fidget-main/` | KiCad project. Open `fidget-main.kicad_pro`. |
| `fidget-main-schematic.pdf` | Schematic. |
| `fidget-main-revB-gerbers-miki.zip` | Gerber and drill files, as manufactured. |
| `board-preview.png` | Picture of both sides. |

## Ordering

The boards were made by JLCPCB with their defaults: 2 layers, 1.6 mm, green, lead-free HASL. Upload the Gerber zip as it is.

Soldering steps are in [`docs/ASSEMBLY.md`](../docs/ASSEMBLY.md).
