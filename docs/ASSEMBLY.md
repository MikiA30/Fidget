# Soldering the board

Everything is through-hole. The XIAO goes on the **back** of the board; the keys, dial and display wires go on the **front**.

## Before you start

- The gold BAT pads under the XIAO are small and lift easily. Touch them with the iron for 2 to 3 seconds at most, and never pull on a wire soldered to one.
- Leave the battery unplugged until the board has passed the USB test.

## Steps

1. **Battery wire.** Solder one red wire, about 3.5 cm long, to the XIAO's BAT+ pad. Hold it down with a dab of glue or tape so it cannot tug on the pad.
2. **XIAO.** Put the pin headers into the board from the back, short side into the board. Feed the red wire through J3 **+** while you seat the XIAO on the headers, USB-C at the top edge. Solder the headers, then the red wire. J3 **−** stays empty.
3. **SW3.** Fit the slide switch, or lay a short bare wire across all three holes and solder it at each one. The battery comes in on the middle hole, so the middle hole must be part of the link. With the link, the battery is always connected and the device sleeps instead of switching off.
4. **Keys.** Press both switches into the front of the board until they sit flat, then solder.
5. **Dial.** Fit the encoder from the front and solder all its pins and both side tabs.
6. **Display.** Cut the push-on ends off the display cable, leaving about 6 cm. Strip, tin and solder each wire into its labelled hole in J1:

   | J1 hole | Display pin |
   | --- | --- |
   | 3V3 | VCC |
   | GND | GND |
   | DIN | DIN |
   | CLK | CLK |
   | CS | CS |
   | DC | DC |
   | RST | RST |
   | BL | BL |

7. **USB test.** Plug in USB-C and upload `firmware/bringup`. Check the display, dial and keys.
8. **Battery.** With the battery unplugged, solder the battery cable into J2, red to **+**. Hold the battery's plug next to the cable's socket and check that red lines up with red. Check with a multimeter that J2 **+** beeps through to J3 **+**, then plug the battery in.
9. **Antenna.** Press the antenna's small plug onto the XIAO's antenna socket. Photos needs it for Wi-Fi.
10. **Firmware and case.** Upload `firmware/fidget`, then fit the case following [`case/README.md`](../case/README.md).
