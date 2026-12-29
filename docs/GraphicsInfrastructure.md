# PixelPanel Graphics Infrastructure

[Back to documentation roadmap](../README.md#documentation-roadmap)

## Logical coordinates

The framebuffer is a 30 × 30 Cartesian image with origin (0,0) at the
bottom-left. Positive x points right and positive y points up. Its row-major
storage is `pixels[y][x]`, using `MyRGB` with 8-bit red, green and blue
components. The scene writes logical positions without needing to know
the wiring of the LED strips.

`PixelFramebuffer::setPixel()` clips out-of-panel writes; `getPixel()`
returns black for out-of-panel reads. The `data()` method exposes the
underlying array for MyGraphics drawing functions. Direct buffer access
requires explicit bounds checking.

## Physical output and timing

Each strip snakes through six consecutive rows (180 LEDs), beginning at the
left edge of its lowest row. The five strips are connected to independent
RMT channels; they do not form one 900-LED serial chain.

![Logical coordinates and five serpentine RMT runs](images/PanelMapping.svg)

| RMT channel / strip | Logical rows | GPIO |
| --- | --- | ---: |
| 0 | 0–5 | 18 |
| 1 | 6–11 | 19 |
| 2 | 12–17 | 25 |
| 3 | 18–23 | 26 |
| 4 | 24–29 | 27 |

For a valid logical position `(x, y)`, PixelOutput computes:

```text
channel   = y / 6         (integer division)
localRow  = y % 6
ledIndex  = 30 * localRow + (localRow even ? x : 29 - x)
byteIndex = 3 * ledIndex
```

The displayed RGB values are scaled by the global brightness percentage
and packed into GRB order (540 bytes per channel, 2700 bytes total).
The five RMT transmissions are started without waiting for each previous
channel to finish; then `show()` waits for all five to finish before
reusing the buffers. They overlap, though the starts are not synchronized
to the same hardware clock edge.

At 800 kbit/s, 180 × 24 bits × 1.25 µs per bit take approximately 5.4 ms
per channel, excluding latch/driver overhead. A single chain of 900 pixels
would take about 27 ms. Parallel streams substantially reduce the time
spent outputting each image. The current code does not overlap rendering
of a new image with transfer of the previous image.

The RMT translator expands GRB bytes into high/low pulse timings on demand,
most significant bit first. At 20 MHz RMT clock (50 ns/tick):

| Bit | High | Low |
| --- | ---: | ---: |
| 0 | 8 ticks (0.40 µs) | 17 ticks (0.85 µs) |
| 1 | 16 ticks (0.80 µs) | 9 ticks (0.45 µs) |

This avoids storing one 32-bit RMT item for every one of the panel's
21,600 color bits (about 86.4 kB of item storage). The packed RGB/GRB
buffers require far less memory. See [PixelOutput.cpp](../src/PixelOutput.cpp).

## MyGraphics and FastLED

The local [MyGraphics](https://github.com/dfreitas-git/MyLibraries)
library originated in the POV_Sphere project. Its primitives draw pixels,
lines, shapes, text and sprites; composite shapes and animations build on
these routines and the particle infrastructure. The panel project creates
shared graphics objects in `main.cpp` and passes references to scenes
that need them. Simpler scenes delegate much of the rendering to
`GraphicsAnimations`; more complex scenes own their algorithms.

MyGraphics is a separate symlinked dependency. The library source itself is
not in the PixelPanel archive. Any edits to the shared checkout are immediately
visible to the build; preserve the tagged library revision for releases.

FastLED effects instead draw to a separate logical `CRGB[900]` buffer, not
to a physical FastLED strip. `FastLEDScene` copies color components into the
panel framebuffer. This keeps the original RMT mapping and scaling common to
both types of scene. See [Scene architecture](SceneArchitecture.md).

## Sprite rendering

BeeScene adds a reusable alternative to drawing every object with primitives.
The sprite type definitions in [SpriteTypes.h](../include/SpriteTypes.h)
use fixed-size arrays of character rows (plus a null terminator). The
actual art and animation frame lists live in
[CharacterSprites.h](../include/CharacterSprites.h). Digits select colors
from each object's palette; dots designate transparent pixels. Multiple
objects can use the same sprite frames with different colors.

Each animation stores a frame-pointer list, frame count, frame period and
loop flag. The scene positions objects in world coordinates, projects them
onto the 30 × 30 view, then calls MyGraphics `drawSprite()`. Draw order
establishes layering; later nontransparent pixels cover earlier pixels.

The scene normally clears the entire framebuffer before drawing a new image.
For any future scene that moves sprites over a persistent background, erase
or redraw their old locations deliberately to avoid unwanted trails.

See the [BeeScene algorithm](Algorithms.md#beescene-sprites-and-camera)
for the animation and world-coordinate details.

## Display bring-up

The TEST menu is a useful first step after changing wiring or output code.
Corner colors verify axis orientation, row and column patterns expose
serpentine mistakes, and color bands distinguish the five RMT outputs.
See [Testing and lessons learned](TestingAndLessons.md#display-commissioning)
for the exact patterns.
