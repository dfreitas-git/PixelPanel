# PixelPanel

PixelPanel is a portable 30 × 30 WS2812 LED display (900 pixels) with an interactive
wireless wand and an unusual optical feature: a motorized diffuser. Four
servo-driven rack-and-pinion mechanisms move the diffuser toward or away from
the LEDs. Close spacing gives readable menus, text and sharp graphics; more
spacing blends neighboring pixels into softer, more organic effects.

The separate PixelPanelWand
uses an IMU to measure orientation and recognize gestures. It sends pose,
gestures and button events to the panel over ESP-NOW. Use the wand to navigate
menus, manipulate animations and play games.

At power-up, the panel enters **Ambient mode**, automatically cycling through
six FastLED-based animations, nominally one minute each. No wand is required
for this mode. Double-click the wand button to enter the main menu; double-click
again from the main menu to return to Ambient mode.

![PixelPanel front view](docs/images/PanelFront.png)

The controller is a dual-core ESP32 Dev Module, with 3.3 V-to-5 V level shifters
for the five LED data streams and an I²C servo driver for the diffuser. The
panel uses a regulated 5 V supply and can run from an AC-powered supply or a
tool battery with a suitable buck converter. Typical measured consumption was
ranged between approximately 5w to a high of 35 W; see the [hardware notes](docs/Hardware.md#power-supply-and-power-routing)
for the important limits of the power design.

Most of the complexity is in the firmware: radio input, menu navigation,
scene selection, diffuser positioning, LED transmission, animation algorithms
and game state machines. This documentation explains the system at that
level, rather than duplicating the C++ implementation.

## Documentation roadmap

### Hardware and operation
- [Hardware](docs/Hardware.md) — electronics, schematic, construction, power and lessons learned.
- [User interface](docs/UserInterface.md) — quick-start controls, navigation, radio events and setup adjustments.

### Software
- [Software architecture](docs/SoftwareArchitecture.md) — program flow, responsibilities, packet queue and timing.
- [Graphics infrastructure](docs/GraphicsInfrastructure.md) — coordinate conventions, framebuffer, physical LED mapping and RMT transmission.
- [Scene architecture](docs/SceneArchitecture.md) — polymorphic scene interface, lifecycle, adding an animation, FastLED integration.
- [Scenes and games](docs/ScenesAndGames.md) — menu names, controls and behavior for every scene and game.
- [Selected algorithms](docs/Algorithms.md) — pond rendering, sprite choreography, marble motion and game state machines.
- [Testing and lessons learned](docs/TestingAndLessons.md) — bring-up, performance measurements, design tradeoffs and troubleshooting.

## Building the firmware

The project was developed on macOS with VSCode and PlatformIO. The authoritative
build configuration is [platformio.ini](platformio.ini).

| Setting | Configuration in this checkout |
| --- | --- |
| Environment / board | `esp32dev` |
| Platform | `espressif32@6.13.0` |
| Framework | Arduino |
| Shared libraries | `symlink://../MyLibraries/PixelPanelCommon`, `symlink://../MyLibraries/MyGraphics` |
| Servo driver | Adafruit PWM Servo Driver Library `@3.0.3` |
| FastLED | `@3.10.10` |
| Build flags | `-D ROWS=30`, `-D COLUMNS=30` |
| Serial monitor | 115200 baud; `monitor_dtr = 0`, `monitor_rts = 0` |

Place the [MyLibraries](https://github.com/dfreitas-git/MyLibraries) repository
alongside the PixelPanel repository:

```text
parent/
  PixelPanel/
    platformio.ini
    include/
    src/
    docs/
    scripts/
  MyLibraries/
    MyGraphics/
      src/
    PixelPanelCommon/
      src/
        WandProtocol.h
```

1. Clone or check out both repositories. The comment in `platformio.ini`
   identifies MyLibraries tag `v1.0` as tested; check out that tag in the
   MyLibraries repository (e.g. `git -C MyLibraries checkout v1.0` from
   the parent directory).
2. Open PixelPanel in VSCode/PlatformIO.
3. Update `upload_port` and `monitor_port` to the actual USB serial port
   on your development computer, or remove those overrides for auto-detection.
4. Verify the actual station MAC addresses and a compatible protocol definition
   in the shared `WandProtocol.h` for **both** devices.  The rev1.0 MyLibrary
   uses version-4 of the wand protocol.
5. Build and upload; observe the startup serial output and use the panel's TEST
   menu to verify output mapping and color before running brighter scenes.
6. With the wand connected, double-click to leave Ambient mode.

For reproducibility, preserve the tested PlatformIO platform and FastLED
versions. The Adafruit caret constraint permits compatible updates; the
symlink dependencies follow whatever is checked out locally. Record the full
resolved versions/commit IDs when tagging a firmware release. The application
uses the legacy RMT driver API and the older ESP-NOW receive-callback signature,
so toolchain upgrades should be tested rather than assumed compatible.

The repository targets a particular 30 × 30 panel. Although the build flags
define `ROWS` and `COLUMNS`, multiple parts of the firmware assume that geometry,
including the RMT layout, menu font, maze data and pond renderer.

## Credits

Built by Dan Freitas, December 2026, in collaboration with ChatGPT during
the design and coding of this project. FastLED examples adapted into this
project retain their original attribution in the corresponding source files.
