# Part dimensions

Everything the case model is built on, in mm. Each group says where its numbers come from:

- **Maker**: the manufacturer's drawing, 3D model or product page.
- **Board**: this project's KiCad board file.
- **Standard**: the usual dimension for that kind of part.
- **Measured**: caliper readings from the assembled device. Heights are from the board's front face.

## Main board (Board)

- 50 × 96 × 1.6, with a notch at the top-left corner (x < -16, y > 41 from the centre) for the keyring pocket.
- Four 2.2 mm holes at (22, 22), (-21.8, 0.5), (-21.5, -44.5) and (21.5, -44.5) from the board's centre.
- Keys at x = ±12.7, y = -11.5. Dial at x = 0, y = -36.5.
- The screen is not fixed to the board. The case holds it, with the centre of its lit area at (0, 26.3).

## Display: Waveshare 1.69" LCD module (Maker)

- Module board 31.50 × 39.00, corner radius 5.5 at the top and 5.0 at the bottom.
- Glass 30.07 × 37.43, corner radius 5.
- Lit area 27.97 × 32.63, corner radius 5. From the glass edge to the lit area: 1.05 at the sides, 1.10 at the top, more at the bottom.
- Glass and module together 3.40 thick. With the connector on the back, 7.10.
- Four M2 holes, 24.30 × 31.80 apart, with brass standoffs fitted on the back.
- Measured: glass face to the ends of the standoffs 5.97, to the top of the plug with its wires in 6.90.

## Controller: Seeed XIAO ESP32-S3 Plus (Maker)

- 21 × 17.8 board, on pin headers on the back of the main board.
- Measured: board front face to the far side of the USB-C socket 8.44. The socket's tip is 97.87 from the board's bottom edge, so it sticks out about 1.9 past the top edge.
- Antenna: a flexible sticker of about 40 × 20 on a thin cable. It needs a flat spot in the back shell, away from the battery.

## Keys: MX-style switches with 1U keycaps (Standard, Measured)

- Standard MX switch: housing 15.6 square, plate line 5.0 above the board, top housing 6.6 above that, 4.0 of travel.
- Keycaps about 18.3 square at the skirt and 7.5 tall.
- Measured: keycap top 19.31 released and 14.72 pressed.

## Dial: EC11-style encoder with push button (Measured)

- Top of the threaded bush 11.30, thread diameter 6.64.
- Shaft tip 21.67, not pressed. A collar of about 1.1 sits between the thread and the shaft.
- Shaft diameter 5.86, D-shaped: 4.32 across the flat.

## Battery: Adafruit 1578 (Maker)

- 29 × 36 × 4.75, with a 102 mm lead and a JST-PH plug.

## Keyring screw (Measured)

- M4 countersunk screw: 24.62 long overall, thread 3.77, head 7.65 across and 2.33 tall.
- M4 nut: 6.64 across the flats, 3.02 thick.
- Split ring of about 25 mm.
