# PixelPanel

The PixelPanel is a 30x30 ws2812 pixel array (made up of five strips of 180 LED's each).
It utilizes a unique servo controlled diffuser who's distance from the LED grid is individually 
controlled by the PixelPanel scenes, games, and menus.  This allows crisp LED display for text and 
shapes (i.e. menus, high-sharpness scenes) and very soft focus for more ethereal scenes. 

The PixelPanel communicates with a hand-held, IMU based, wand via ESP-NOW wireless protocol.  The wand
is used to control what scenes are displayed on the panel, navigate the menu system, and to interact with the 
scenes (the wand will transmit pitch/roll pose orientation, acceleration and gestures used to control
scene parameters).  The PixelPanel boots up into "Ambient Mode" where animations from the FastLED scene
are automatically cycled through once a minute.  The wand is not required for this.

The PixelPanel requires only a single +5v@10A supply .  For outdoor use, an adapter that plugs into a 60v/5Ah 
tool battery (feeding a 60v->5v converter) is used and will run the panel comfortably for about eight hours 
(same as the wand battery duration).   For debugging or indoor use, the Panel is connected to a
110v->5v power supply.

The circuitry used to drive the panel is very simple:  An ESP32 Dev module, a pair of 3.3v->5v level shifters,
and a servo-driver board.  The complexity is in the software which implements a menu system, the wireless
communication,  diffuser positioning, LED streaming, active-scene management, and individual scene rendering and 
game state machines.  

VSCode/PlatformIO is the development environment used.  All files are gitHub revision controlled with library
versions pinned and code releases tagged providing a consistent checkout/build.

## Documentation roadmap

### Hardware
- [Hardware](./docs/Hardware.md) — LED placement, power supply, schematic, and physical build photographs.

### Software Architecture and Class Overview
- [Software](./docs/SoftwareArchitecture.md) — main.cpp, task scheduling, framebuffer ownership, and RMT transmission.

#### User Interface
- [UserInterface](./docs/UserInterface.md) — Menu navigation, PanelController, wand communication, and diffuser control.

#### Graphics Infrastructure
- [GraphicsInfrastructure](./docs/GraphicsInfrastructure.md) — GraphicsPrimitives, coordinate conventions, sprite rendering, and framebuffer mapping.

#### Scene Architecture
- [SceneArchitecture](./docs/SceneArchitecture.md) — The virtual base class, scene lifecycle, and pose/gesture interfaces, Ambient FastLED animations.

#### Scenes and Games
- [ScenesAndGames](./docs/ScenesAndGames.md) — Individual algorithms, state machines, and interesting implementation decisions.

## Building the firmware

The project was developed in VSCode using PlatformIO. The build configuration is
in `platformio.ini`.

| Setting | Configuration in the supplied firmware |
| --- | --- |
| Environment / board | `esp32dev` |
| Platform / framework | `espressif32` / Arduino |
| Shared library | `symlink://../MyLibraries/MyGraphics` |
| Shared library | `symlink://../MyLibraries/PixelPanelCommon` |
| Serial monitor | 115200 baud |
| USB build flags | `ARDUINO_USB_MODE=1`, `ARDUINO_USB_CDC_ON_BOOT=1`, `-D ROWS=30`, `-D COLUMNS=30` |
| PWM library | Adafruit PWM Servo Driver Library, `@^3.0.3` |
| FastLED library | FastLED, `@^3.10.10` |
| Serial Monitor | `monitor_drt = 0`, `monitor_rts = 0` |

The shared library (files can be found at: https://github.com/dfreitas-git/MyLibraries) must be present relative to the project directory:

```text
PixelPanel/
    platformio.ini
    include/
    src/
    README.md
    docs/
MyLibraries/
    PixelPanelCommon/
        src/
            WandProtocol.h
```

1. Open the PixelPanel project in PlatformIO.
2. Update `upload_port` and `monitor_port` to match your ESP32 Dev Board USB serial device
   (the checked-in settings are specific to the original Mac), or allow
   PlatformIO to detect the port if appropriate.
3. Configure the devices' actual station MAC addresses in the shared
   `WandProtocol.h`. Ensure both wand and PixelPanel are built with a compatible
   copy of this header; the supplied version is protocol v4.
4. Build and upload to the ESP32 Dev board.
5. Use the wand doubleClick to exit Ambient mode and enter the main menu display.

The current `platformio.ini` has the pinned Espressif platform version and library versions. 
Note that MyLibraries is a separate git repository that has been tagged.  After creating your
local git repository with git init, you can use "git checkout \<tag-version\>" to populate 
the MyLibraries files.
Preserve these known-working local toolchain and library versions when reproducing the build, especially
because the firmware uses the channel-based Arduino LEDC API and the older ESP-NOW send-callback signature.

## Credits

- Built by Dan Freitas, December 2026, in collaboration with ChatGPT during design and coding of this project.
