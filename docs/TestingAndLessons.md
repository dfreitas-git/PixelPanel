# PixelPanel Testing and Lessons Learned

[Back to documentation roadmap](../README.md#documentation-roadmap)

This page records development observations and provides a short checklist
for changes to the firmware or the physical assembly. Historical timing
figures are approximate, measured on the original hardware during development;
they are not benchmarks of every scene in this exact checkout.

## Display commissioning

Use the TEST menu with a modest initial brightness.

| Pattern | Expected image (current code) | What it checks |
| --- | --- | --- |
| CORNR | Bottom-left red; bottom-right green; top-left blue; top-right white | Orientation and RGB ordering |
| ROWS | Blue horizontal line at y = 15 | Logical rows and serpentine mapping |
| COLS | Blue vertical line at x = 15 | Logical columns across all five runs |
| BAND | Six rows per band; bottom to top red, green, blue, cyan, magenta | Individual channels and strip ordering |
| COLOR | Entire panel dim red (RGB 32,0,0 before global scaling) | Color uniformity, continuity, brightness |
| PIXEL | Red pixel at (0,0) | First LED and coordinate origin |
| DIAG | Red rising and green falling diagonals | Full-matrix mapping |

Then verify the physical controls, diffuser travel, neutral-pitch arming,
menu repeat, click/back behavior and each interactive scene. Verify a
wand-free cold boot enters Ambient mode and advances automatically.

## Profiling

Set `DEBUG_PRINT` in [Globals.h](../include/Globals.h) to 3 to print average
and maximum main-loop duration, count and heap statistics about every five
seconds. These measurements include rendering, buffer conversion, RMT wait
and other loop work. They are not exclusively the scene renderer time.
If a scene uses a separate update interval, repeated transmission of the
same image must not be counted as new frames.

| Development test | Approximate observed loop time | Observation |
| --- | ---: | --- |
| ESP-NOW processing only | 3 µs | Low overhead without rendering/output |
| Render menu without LED output | 167 µs | Menu drawing inexpensive |
| Menu + RMT output | 6.2 ms | Most time is in LED transmission |
| Typical simple scene + output | 6.4 ms | Plenty of capacity; many effects update at slower intervals |
| Reflecting Pond | 49 ms | About 20 loop iterations/s; compute dominates |
| Pond with bubbles | +0.3 ms | Bubble layer added little cost |
| Marble board, 120 marbles | 6.8 ms | Occupancy-map approach kept motion inexpensive |
| Experimental 600 marbles | 8.4 ms | Tested during development only; engine capacity now 120 |
| Wave2d five-point stencil | 8.06 ms | Less costly than nine-point, visually similar on panel |
| Wave2d nine-point stencil | 11.02 ms | Little observed visual gain |
| Five bouncing balls | 6.23 ms | Subpixel drawing inexpensive |

Historical bouncing-ball test: reported free heap ~172 kB and minimum
~171.9 kB. Record build revision, library revisions, active effect/settings
and whether debug serial printing is enabled when repeating tests.

The FastLED integration increased flash use in an early trial from
about 63% to 67%, with little RAM change in that measurement. Adding
Wave2d at 4× supersampling caused a core dump in the integrated app, even
though a standalone test ran at that setting. 2× worked and is the current
configuration. The exact cause was not established; don't assume it
was solely a RAM shortage. Five-point stencil retained because it was
visually similar and faster on the actual panel.

## Notable design lessons

- The RMT hardware and five independent short strips already provide
  fast output. Before adding tasks or cross-core buffer handoffs, profile
  the bottleneck. The slow pond scene is computational, not primarily
  a radio or menu problem.
- The occupancy grid was much cheaper for marble collisions than
  checking every pair. Gravity sorting or randomizing update order
  was explored; simple fixed-order iteration was adequate in practice.
  Yaw alignment drifted over time; roll/pitch control was more practical.
- A fixed physical time step avoids changes in the simulation when
  rendering speed changes. Bound catch-up and reset time bases after
  entering states/scenes; the BeeScene reset bug demonstrated why.
- Direct writes to a FastLED buffer during early Bouncing Balls tests
  caused a crash when coordinates went outside the matrix. Bounds-checked
  drawing helpers are essential, especially for objects intentionally
  spawned above the display. Subpixel blending and a small amount of
  diffusion made the final balls much smoother and rounder.
- For text and games, minimize optical blur. Noise, FlowField and pond
  effects benefit from substantially greater blur. Select visually on
  the real panel, rather than solely from the raw 30 × 30 image.
- The same high-level abstraction serves a game and an animation. This
  simplified event dispatch and menus while still allowing each scene
  complete control of its own algorithm.

## Troubleshooting

| Symptom | First checks |
| --- | --- |
| No LED output | Regulated power, grounds, ESP32 startup messages, RMT initialization, brightness pot and BRITE. |
| One six-row band missing | Corresponding GPIO/level shifter, strip data input and power injection; use BAND test. |
| Alternate rows reversed | Compare actual strip wiring with mapPixel() serpentine rule. |
| Cannot read menu | Minimum-spacing pot, frame flatness, servo alignment and focus. |
| Menu will not move | Link and compatible wand protocol, then return pitch to neutral to arm navigation. |
| Single-click does nothing at boot | It is intentionally ignored in Ambient mode; double-click exits. |
| Gesture absent or repeated | Protocol compatibility, session/event sequence, age check, radio queue saturation and wand recognition; see wand documentation. |
| Game/effect behaves differently after re-entry | Review begin(), timers and state reset/retention policy. |
| Reset or erratic behavior with bright effects | Reduce load; investigate supply voltage/current, temperature, wiring and buffer bounds. Do not assume the scene alone is the cause. |

Use `DEBUG_PRINT` modes 1 (selected gesture logs), 2 (diffuser values),
3 (profiling) and 4 (roast model trace) as needed. The original wand
documentation covers the companion device's radio, button and motion
recognition diagnostics.

## Regression checklist after editing a scene

- Verify first entry, exit and re-entry, including waiting in the menu before re-entry.
- Test button modes, accepted gestures and continuous pose independently.
- Try extreme tilt, edge coordinates, slow renders and long idle periods.
- Check that only the intended scene state survives re-entry.
- Run TEST patterns after modifying graphics infrastructure or physical mapping.
- Confirm that the preferred diffuser changes at expected transitions and
  that the pot-defined minimum is respected even for menus.
- Measure loop time, free/minimum heap and visible animation quality with
  serial debug off for normal use.
