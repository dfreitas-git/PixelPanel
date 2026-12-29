# PixelPanel Scenes and Games

[Back to documentation roadmap](../README.md#documentation-roadmap)

This catalog follows the order of registration in `main.cpp`. The menu
names match the firmware. Exit any running scene/game with a double-click.
Pose means continuous roll or pitch; gestures are separate recognized events.

## SCENE

| Menu | Scene and effect | Wand controls | Preferred blur |
| --- | --- | --- | ---: |
| CHKRB | [Checkerboard](../include/CheckerBoardScene.h) — colored squares | Roll: size; pitch: color | 0 |
| EYES | [Eyeballs](../include/EyeballScene.h) — a pair of eyes looking at the viewer | Roll/pitch: pupil direction; ThrustIn: blink | 0 |
| STAR | [Shooting Stars](../include/ShootingStarsScene.h) — fading, randomly directed stars | Roll: number of stars; pitch: speed; swipe: super-star in swipe direction | 60 |
| PAC | [Pacman](../include/Pacman1Scene.h) — large chomping figure | Roll: speed; pitch: vertical position | 0 |
| POND | [Reflecting Pond](../include/ReflectingPondScene.h) — water, reflections and ripples | Either thrust: ripple; swipe: skipping stone or bubble trail; single-click toggles swipe effect | 73 |
| SCOPE | [Oscilloscope](../include/OscilloscopeScene.h) — reference, adjustable sine wave and result | Single-click cycles four modes; roll: frequency or phase; pitch: amplitude in frequency modes | 0 |
| SPIRL | [Archimedean Spiral](../include/ArchimedeanSpiralScene.h) — spiral with traveling color boundary | Roll: fill speed; pitch: vertical scale; single-click toggles bounce/wrap of the color boundary | 0 |
| FIREW | [Fireworks](../include/FireworksScene.h) — rising rockets and falling explosion showers | Roll: gravity; pitch: interval between launches | 10 |
| MARBL | [Pixel Marbles](../include/PixelMarblesScene.h) — 120 colorful rolling marbles and obstacles | Roll/pitch: tilt virtual board; single-click cycles board shapes | 0 |
| HIKE | [BeeScene](../include/BeeScene.h) — two hikers disturb a bee nest, then escape | Automatic story; no interactive scene controls | 0 |
| F.LED | [FastLEDScene](../include/FastLEDScene.h) — six ambient animations | Single-click: next effect; ThrustIn in FlowField: change emitter mode | varies |

Blur in this table is the scene default before the global DIFFO adjustment
and pot-defined minimum. The source header is authoritative when tuning.

### Notes on the interactive effects

**Checkerboard, Eyeballs, Shooting Stars, Pacman and Fireworks** are
relatively thin scene wrappers around the original MyGraphics animation
engine. They translate scene-specific inputs into settings and delegate
drawing to `GraphicsAnimations`. Firework stars and shooting stars use
the shared particle infrastructure. Many of these scenes demonstrate how
the same pose can control entirely different effects.

**Reflecting Pond** separates user interaction (thrust drops, swipe bubble
or skipping-stone effects) from the mathematical renderer. The latter
combines waves of different wavelengths and directions rather than solving
a physical water simulation. See [pond rendering](Algorithms.md#reflecting-pond).

**Oscilloscope** is a visualization of sine-wave superposition, not a
hardware oscilloscope. It draws sample values across x and connects
widely spaced samples with line segments. The reference is fixed; the
four modes are F+ (frequency/sum), F− (frequency/difference), P+
(phase/sum), P− (phase/difference). In the phase modes amplitude and
frequency are fixed and roll varies phase. High-amplitude results may
extend beyond the visible display.

**Archimedean Spiral** samples a spiral whose radius grows with its angle.
Vertical scaling changes the apparent aspect ratio and can invert the
spiral for a flipping effect. The moving boundary separates two colors;
at an endpoint a new randomly generated color is introduced. Bounce
mode reverses the direction of the boundary, while continuous mode wraps
it around. The previous direction determines the continuous fill direction
when switching modes.

**Pixel Marbles** uses `MarbleEngine` to move marbles, record occupancy and
avoid other marbles/obstacles. The five boards are empty, diamond, pegs,
baffles and funnel. Single-click changes board and repopulates marbles.
It is a visually convincing simplification rather than a full rigid-body
physics simulation. See [marble motion](Algorithms.md#marble-motion-and-collision-avoidance).

**BeeScene** demonstrates frame-based sprites, a side-scrolling background,
a coordinated story and bee particles. See
[sprites and camera](Algorithms.md#beescene-sprites-and-camera).

## GAMES

| Menu | Goal | Control |
| --- | --- | --- |
| BUMPR | [Colliding Pixels](../include/CollidingPixelsScene.h) — time a thrust to coincide with two moving pixels meeting; complete 15 rounds | ThrustIn to attempt; single-click during retry window to replay level; otherwise restart |
| ROAST | [Marshmallow Roast](../include/MarshmallowRoastScene.h) — reach 100% doneness without burning; lowest time wins | Pitch controls stick and marshmallow height; single-click on result starts again |
| MAZE | [Marble Maze](../include/MarbleMazeScene.h) — tilt through maze to green finish without falling into red holes | Roll/pitch to move; single-click while playing selects next maze; on result/failure retries current maze |

### Colliding Pixels

The game has a countdown before each round. Straight, reflected and sinusoidal
trajectories get progressively more challenging. Only the first ThrustIn
during play counts; distance between the two positions at the attempt determines
the score. A missed round presents a seven-second retry screen after its brief
result screen. Success advances to the next round; after the last success or
an expired retry window, the game displays total and best scores.

The round designer can use the supplied Python scripts to construct and
check new paths. See [trajectory design](Algorithms.md#colliding-pixels)
and the two README files in [scripts](../scripts).

### Marshmallow Roast

The height of the marshmallow above the coals controls heating; heat is
absorbed over time, causing the marshmallow to brown. Random flare-ups
increase fire intensity, so the player must react before ignition.
Smoke indicates increasing temperature. If the marshmallow burns, raise
the stick to release it and watch sparks as it falls into the fire.
Successful rounds display the current and best time. Burned rounds are
unscored. See [heat and roasting states](Algorithms.md#marshmallow-roast).

### Marble Maze

The maze uses the same physics engine as Pixel Marbles with one marble and
slower gravity/higher drag. Maze walls occupy the engine's obstacle grid;
holes and the finish are passable cells with game-specific meaning. There
are four levels in [mazes.h](../include/mazes.h). On reaching the finish
the elapsed and best times are displayed; a hole ends the round. See
[maze maps](Algorithms.md#marble-maze).

### Score retention

All scores are RAM-only, with no persistence to flash. BUMPR retains
its best score even after leaving the game and returning (until reset/power
cycle). ROAST resets its best time when re-entering the scene; MAZE also
resets best on scene entry or changing levels. All retain their own best
during retries within the applicable session.

## F.LED effect order (also Ambient mode)

| Effect | Implementation concept | Preferred blur |
| --- | --- | ---: |
| [Bouncing Balls](../src/FastLEDAnimations/BouncingBalls.cpp) | Five independent gravity-driven balls, damped bounces and subpixel shading | 30 |
| [Fading Dots](../src/FastLEDAnimations/FadingDots.cpp) | Random colored pixels fade into black | 70 |
| [Noise](../src/FastLEDAnimations/FastLEDNoise.cpp) | Time-varying coherent noise maps to HSV hue | 70 |
| [FlowField](../src/FastLEDAnimations/FlowField.cpp) | Color emitters advected by fixed-point noise-driven flow; thrust cycles emitter mode in manual F.LED | 70 |
| [Wave2d](../src/FastLEDAnimations/Wave2d.cpp) | FastLED's 2D wave simulation with periodic impulses, cylindrical X boundary, 2× supersampling and five-point stencil | 70 |
| [FireMatrix](../src/FastLEDAnimations/FireMatrix.cpp) | Moving noise with height-dependent attenuation and a fire palette | 10 |

Bouncing Balls is described further in [Selected algorithms](Algorithms.md#bouncing-balls).
For measured performance and the rationale for Wave2d settings see
[Testing and lessons learned](TestingAndLessons.md).

## TEST

Test patterns do not appear in the SCENE list. They are reached through the
TEST submenu and share one TestScene object that delegates to
[TestPanel](../src/TestPanel.cpp). See the
[commissioning checklist](TestingAndLessons.md#display-commissioning).
