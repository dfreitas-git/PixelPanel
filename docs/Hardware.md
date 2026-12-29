# PixelPanel Hardware

[Back to documentation roadmap](../README.md#documentation-roadmap)

## Circuit design

The controller uses an ESP32 Dev Module to drive a 30 × 30 grid of WS2812
LEDs, arranged as five separate 180-pixel serpentine runs. Two level-shifter
modules translate the five ESP32 data signals from 3.3 V logic to the LED logic
level. Two potentiometers connect to ADC inputs and a PCA9685 I²C PWM board
controls four diffuser servos. The circuitry is simple enough to assemble on
a prototyping board rather than a custom PCB.

| Function | Connection |
| --- | --- |
| LED runs 0–4 (bottom to top) | GPIO 18, 19, 25, 26, 27 |
| Minimum diffuser spacing potentiometer | GPIO 34 |
| Global brightness potentiometer | GPIO 35 |
| PCA9685 I²C data / clock | GPIO 21 / 22, as drawn in schematic |
| Diffuser servos | PCA9685 channels 0–3, 50 Hz |
| Supply | Regulated 5 V at the power distribution terminals |

Note: An 8200uF/25v capacitor was added at the Panel power inputs.  This
was necessary to filter the large servo current spikes that were causing 
enough IR drop to reset the ESP32.

The schematic also includes convenient data and ground probe points for
examining the strip signals with an oscilloscope. The installed wiring should
be checked against the schematic before repair or replication. The supplied
schematic image covers the controller (page 1); it is not a complete drawing
of the battery converter, high-current distribution or servo power wiring.

![Panel controller on prototyping board](images/PanelController.png)

### Schematic

[Open the full-resolution controller schematic](schematics/PixelPanelSchematic.png).

![Controller schematic](schematics/PixelPanelSchematic.png)

## Mechanical design

The panel is a shallow wooden box approximately 60 × 60 cm, standing on
rotating feet. A 0.020-inch white matte acrylic diffuser is mounted in
a narrow frame that slides within the box. Four servo-driven rack-and-pinion
assemblies, one at each corner, adjust its distance from the LED surface.

![Panel with LEDs exposed](images/PanelLEDs.png)

The tolerances between the box and sliding frame are tight. Oak hardwood was
chosen for the frame to retain the wooden appearance; aluminum would have
been easier to keep straight and dimensionally stable. 3D-printed covers tidy
the wiring and protect the exposed rack-and-pinion mechanisms.

| Rack and pinion | Mounted servos |
| --- | --- |
| ![Rack and pinion](images/RackAndPinion.png) | ![Mounted servo assemblies](images/MountedServos.png) |

![Box and sliding frame](images/BoxAndFrame.png)

| Front | Rear |
| --- | --- |
| ![Front of panel](images/PanelFront.png) | ![Rear of panel](images/PanelRear.png) |

### Diffuser calibration

The software expresses spacing as a logical percentage, not an absolute
distance: 0 is closest, 100 farthest. The physical potentiometer sets the
minimum allowed position. The scene requests its own preferred amount of blur,
possibly adjusted by a global menu offset.

The four pulse endpoints, direction flags and PWM frequency are defined in
[Diffuser.h](../include/Diffuser.h). The current servo endpoints are 200–500
PCA9685 counts and the pulse direction is reversed in software. These values
are calibrated for the original mechanism, not universal servo specifications.
Verify the travel direction and usable range for each corner; do not assume
software percentages are mechanical clearance measurements. Position feedback
is not implemented: the controller sends a commanded position, not a measured one.

## Power supply and power routing

The original panel was designed to be portable. A regulated 5 V supply feeds
the LEDs and controller. For indoor operation an AC-powered supply is used;
for outdoor operation a nominal 56/60 V-class, 5 Ah tool battery and buck
converter were described during construction. The original runtime target was
roughly eight hours; actual panel runtime depends on animation selection,
brightness, servo activity, converter efficiency and usable battery capacity.

The build notes identify a 100 W supply and ordinary measured (high LED activity animation) 
consumption of approximately 35 W (about 7 A at 5 V). These are not the same as the theoretical
maximum of the display:

| Case | Approximate 5 V current | Power |
| --- | ---: | ---: |
| Typical pattern@ full-brightness pot setting | 7 A | 35 W |
| Typical pattern@ half-brightness pot setting | 3.5 A | 17.5 W |
| 100 W supply nameplate equivalent | 20 A | 100 W |
| 900 LEDs × 60 mA (conservative full-white assumption) | 54 A | 270 W |

The 60 mA figure is a conservative assumption for the original LED type;
actual strip current depends on the WS2812 variant. The normal scenes intentionally
avoid sustained full-brightness, full-white operation. The brightness setting
scales RGB values, but it does **not** measure current or enforce a calibrated
power budget. Supply current limiting alone is not proof that wiring,
connectors, LEDs or the source are protected in all fault conditions.

The high-current battery supply is fused in the original build. Positive and
ground bus wires run vertically along both sides of the matrix, with power
injection connections soldered to the strips. This reduces reliance on the
thin copper traces along the entire LED run.

![Side power rails and LED strip connections](images/PowerRails.png)

## Notable items from construction

- The first cooling vents were drilled around the perimeter of the box. When
  the diffuser was pulled close to the LEDs, its frame covered those openings.
  Moving the vents to horizontal rows at the top and bottom of the back of the
  box worked adequately in the author's observed ~30 W use without a fan.
  This observation does not establish adequate cooling for higher loads.
- Flatness of the thin diffuser sheet is critical. Waves or bulges are especially
  noticeable in the minimum-spacing position.
- Allow adjustment of the rack-and-pinion mounts. The four corners must move
  together without the frame catching on the box or the servos binding.
- Rear vent holes allowed ambient light to shine through the diffuser.
  3D-printed plugs with offset baffles blocked the light while allowing airflow.
- Evaluate diffusion on the actual display. A pixel-perfect simulation of the
  graphics alone cannot reproduce the optical blending that makes the panel unique.
- During testing, it was noted that the servo surge current was enough to cause panel
  reboots when an ammeter had been inserted to measuring average current draw.  Further
  measurements showed the 5v supply was degraded to 4.19v at the ESP32 after accounting 
  for the IR drop in the test leads, DMM series resistance and the series diode to isolate 
  the ESP32 Vin when both Vin and USB power are connected.  Given this, an 8200uF/25v 
  capacitor was added to the Panel power connector to compensate for the momentary servo
  surge.  That cured the panel reboot issue.
