# Selected PixelPanel Algorithms

[Back to documentation roadmap](../README.md#documentation-roadmap) ·
[Scene catalog](ScenesAndGames.md)

This page explains the less obvious implementation choices, not each member
or line of code. The scene headers contain the current tuning constants;
the diagrams show the control flow of the supplied checkout.

## Reflecting Pond

[ReflectingPondScene.cpp](../src/ReflectingPondScene.cpp) handles interactions
and [ReflectingPondCore.cpp](../src/ReflectingPondCore.cpp) computes the
water surface. Separating the two makes it possible to experiment with
the water appearance independently of the wand and application.

![Pond synthesis and compositing](images/PondFlow.svg)

The base surface is the sum of five directional traveling sine waves.
Each wave has a wavelength, amplitude, phase offset, direction and speed.
Taking the dot product of a pixel position and the direction of a wave
gives the distance along that wave. Adding its time-dependent phase and
summing the five amplitudes produces a smoothly evolving height field
without numerically integrating a fluid simulation.

ThrustIn or ThrustOut introduces a small disturbance at a randomly chosen
interior point. The core keeps a three-slot circular ripple buffer. Each
disturbance is a radial wave packet with a traveling wavefront, a localized
Gaussian envelope and an exponential amplitude decay. The tuning variables
are propagation speed (pixels/s), wavelength (pixels), and lifetime (seconds).

A 32 × 32 height array gives the 30 × 30 display a one-pixel halo so every
pixel has neighbors for centered-difference slopes. Three color modes are
available:

- HEIGHT_COLOR: map height to a subdued blue/green palette (currently selected).
- SLOPE_LIGHT: shade the surface according to a virtual directional light.
- HYBRID: blend height and slope.

A separate four-wave shimmer field produces rare high crests. Only values
above a normalized threshold contribute highlights, with a cubic response
and optional coupling to the base height. This creates brief sparkling
points without making the entire surface bright. The tuning variables are:
speed, intensity, shimmer strength, threshold and preferred diffuser.

Swipes add effects along a line through the screen center in the swipe
direction. A single-click switches between the three-drop skipping-stone
effect  and a bubble trail.  Bubble particles live in a fixed
160-entry ring buffer; they have random positions, brightness, lifetimes
and additive fading. The bubble layer is composited after the core water
image.

The trigonometric, exponential and per-pixel calculations make this the
most expensive scene tested. Unlike Wave2d, this scene constructs a height
field analytically every render rather than updating a discrete wave
simulation.

## BeeScene: sprites and camera

[Scene implementation](../src/BeeScene.cpp) ·
[Sprite definitions](../include/CharacterSprites.h)

A 30 × 30 view is too small to show the whole story at once. The scene
therefore uses a 300-pixel-wide virtual world with fixed trees/rocks/nest
and two independently animated characters.

![BeeScene story timeline](images/BeeStates.svg)

World x increases toward the left in the displayed scene. The camera
tracks the first character and converts world x into screen x by
`round(cameraX - worldX)`. This makes the characters travel visually from
right to left and allows background sprites to move off-screen naturally.
The camera is clamped to the virtual world. A render-time layer order of
ground, background, characters, bees, and final text determines occlusion.

Character art is stored as 13 × 22 ASCII sprite frames; background art
uses 21 × 30 frames. An animation points to a list of frames. Its frame
period, frame count and loop flag control advancement. The same walking
frames are used by both characters with different colors and an initial
phase offset; each advances one world pixel per walking/running frame.

After the lead character reaches the nest trigger, the hikers stop and
bees emerge for 1.5 s. Up to 30 bee particles are spawned and assigned
targets (roughly 20% to the first character and 80% to the second).
Their world-space velocity is directed toward the character, with
random perturbations and re-steering when they move outside a radius of
seven pixels. The hikers hop/swat for two seconds then run away. After
reaching a specified world position they stop, the bees disappear and
the final message scrolls before the scene resets.

Character animation, bee physics (20 ms fixed step) and rendering
(20 ms target) have separate timing. An earlier version encountered an
unsigned time underflow on scene reset when a cached timestamp predated
newly initialized clocks. The current code returns immediately from that
reset path and bounds bee catch-up to five steps, dropping any further
backlog.

## Marble motion and collision avoidance

[MarbleEngine.h](../include/MarbleEngine.h) ·
[MarbleEngine.cpp](../src/MarbleEngine.cpp)

The engine is shared by PixelMarblesScene and MarbleMazeScene, but each
scene owns an instance. The goal is smooth, convincing motion and piling
up around obstacles, not a conservation-of-energy simulation.

Each marble has floating-point position, velocity, and color.
The occupancy map is a 30 × 30 array of signed indices:
−1 = empty, −2 = static obstacle, nonnegative = index into the marble
array. The rounded position associates a marble with a single cell.
Cells are checked directly rather than comparing a marble against every
other marble.

![Fixed-step marble update](images/MarbleFlow.svg)

The scene remaps tilt outside a three-degree deadband onto a range of
±30° and computes horizontal/vertical acceleration proportional to
the sine of roll/pitch. A ten-millisecond physics step:

1. Adds acceleration to velocity and applies exponential drag. Very
   slow coasting stops when the corresponding gravity component is zero.
2. Clamps velocity. At 75 px/s and 10 ms, each axis moves at most 0.75
   pixel per step before collision deflection; the header checks this
   constraint at compile time.
3. Attempts X motion. If the destination is in bounds and unoccupied
   (or the marble's own cell), update position and occupancy.
4. If blocked, reduce velocity in that direction. At stationary obstacle
   corners, optionally add a perpendicular component to help the marble
   slide around sloping or stair-stepped edges.
5. Repeat for Y motion with the updated X cell, then proceed to the next marble.

The occupancy map is updated in place, so marbles cannot share a rounded
cell. The sequence is deterministic and X-first; it can favor some marbles
or directions in crowded situations. Collisions damp motion rather than
exchange momentum. The current 120-marble scene can tune gravity (px/s²)
(before tilt scaling), drag (pixels/s) and collision retention (0-1.0). The engine
also bounds obstacle writes, so board definitions can extend beyond the
visible edge without corrupting storage.

PixelMarblesScene handles board patterns, marble initialization, input
interpretation and rendering; MarbleEngine handles motion, velocity,
obstacles and occupancy. Physics and rendering are decoupled
(10 ms step / nominal 20 ms render).

### Marble Maze

[MarbleMazeScene.cpp](../src/MarbleMazeScene.cpp) · [mazes.h](../include/mazes.h)

The maze uses one marble, less gravity and more drag to make the marble more
controllable. The map in `mazes.h`
is a human-editable rectangle of 30 character rows, each exactly 30
characters, plus its terminator:

| Symbol | Meaning |
| --- | --- |
| `#` | Wall (engine obstacle) |
| `.` | Normal passable cell |
| `S` | Start (one per maze) |
| `H` | Drop hole (red) |
| `F` | Finish (green; may be multiple cells) |

The loader maps text row 0 to screen y = 29, so the ASCII art looks like
the panel. Only walls occupy obstacle cells. Separate game metadata marks
holes and finishes. After each fixed physics step the scene checks the
marble's rounded position; holes cause GameOver, a finish records elapsed
time and enters Result. Single-click retries from either result; during
play it advances to the next level and resets its best time.

To add a maze, edit `mazes.h`, use one S and at least one F, ensure all
rows have the specified width, and add the new array to `levels[]`.
`NUM_LEVELS` is derived from that table. Test reachability and gameplay
with the real wand because an open grid path alone does not guarantee
easy control.

## Colliding Pixels

[CollidingPixelsScene.cpp](../src/CollidingPixelsScene.cpp) ·
[CollidingPixelsScene.h](../include/CollidingPixelsScene.h)

![Colliding Pixels game states](images/CollidingStates.svg)

The motion is analytic, not frame-to-frame integration. A linear
trajectory is defined by a start position, target position and duration;
the velocity is the required displacement divided by time. The optional
sine term offsets this base path perpendicular to its direction, with
a specified amplitude and number of cycles over the duration.

For reflections, the **method of images** unfolds the panel into mirror
tiles. Specify a virtual target (mirror 0 is the real panel, +1 the
next tile, −1 the previous) and follow a straight line to it. At
evaluation, each virtual coordinate is folded with a triangular wave of
period 58 = 2 × 29. A trajectory that leaves the physical panel appears
to bounce from its edge.

![A reflected trajectory unfolded and folded](images/ReflectedPath.svg)

Arbitrary curved trajectories may meet before their endpoint (or may never
coincide), so their first close approach must be checked and its time recorded
separately from the durations. The two Python scripts in the project help design
or validate rounds:

- [colliding_pixels_generator.py](../scripts/colliding_pixels_generator.py)
  searches or validates reflected paths. See its
  [README](../scripts/colliding_pixels_generator.README).
- [colliding_pixels_curves.py](../scripts/colliding_pixels_curves.py)
  searches for close approaches along specified linear/sine paths; see
  its [README](../scripts/colliding_pixels_curves.README).

Paste candidate trajectory definitions into `setupRound()`, set its
collision time, update `FINAL_ROUND` if adding a level, and test for
earlier unintended close encounters. The scripts work in continuous
coordinates; LED rounding can affect the apparent point of collision.

### Scoring

On ThrustIn, the handler stores the panel's current local `millis()`.
It then evaluates both positions at that instant relative to the start
of the round. One attempt is allowed. The score is based on Euclidean
distance before pixel rounding:

| Separation (pixels) | Points |
| --- | ---: |
| ≤ 0.5 | 100 |
| ≤ 1.5 | 75 |
| ≤ 2.5 | 50 |
| ≤ 3.5 | 25 |
| > 3.5 / no attempt | 0 |

A shot later than the intended collision time + 180 ms scores zero.
This approach avoids dependence on the position actually drawn in the
previous frame, but it still includes detection, radio and queue delay;
it does not reconstruct the wand's physical gesture time.

The 3 s countdown, 1.7 s result display and 7 s retry window are
local state timers. A successful nonfinal round goes directly to the
next countdown. A missed round can be retried from the Retry screen
without losing accumulated score; otherwise the final screen displays
total and best score.

## Marshmallow Roast

[MarshmallowRoastScene.cpp](../src/MarshmallowRoastScene.cpp) ·
[MarshmallowRoastScene.h](../include/MarshmallowRoastScene.h)

![Marshmallow Roast states](images/RoastStates.svg)

This is a game model, not a thermal simulation of real food.
Pitch rotates a 25-pixel stick attached to an off-screen pivot, controlling
the marshmallow height above the coal bed (y = 4). Heat falls with distance
according to a simple inverse-quadratic function:

```text
d = max(0, marshmallowY - COAL_Y)
H = fireIntensity / (1 + (d / HEAT_SCALE)^2)
temperature += (HEATING_RATE * H
                - COOLING_RATE * (temperature - AMBIENT_TEMP)) * dt
doneness += max(0, temperature - COOKING_THRESHOLD) * COOKING_RATE * dt
```

All temperature values are internal game parameters. Tuneable temperature
parameters are: ambient, cooking threshold, smoke threshold, ignition
threshold and cooking rate. Heating has inertia; doneness only
increases, but moving away from the fire allows internal temperature to
fall. If temperature stays above ignition threshold, the ignition timer
increases; otherwise it decreases at twice elapsed time. At 0.75 s of
accumulated ignition time the marshmallow burns. In the current code,
reaching doneness 100 is checked first.

Random flare-ups make the game interactive rather than simply waiting at
a fixed height. They ramp the intensity from 1 to 3.5 over 200 ms, hold
600 ms, and fall back over 1000 ms. Subsequent flare intervals are random
between approximately one and four seconds. The same intensity drives
flame height and heating. On burning it is reset to normal so the falling
marshmallow is visible instead of hidden by high flames.

The display uses a textured 6 × 6 marshmallow rotated with the stick,
six randomized extra-browned interior pixels, ten flickering triangle
flames and 160 pooled smoke/spark particles. A state machine separates
Roasting, Burned (raise above drop height, fall, sparks) and Result.
The score is elapsed time to doneness 100, with the lowest successful
time retained until the scene is re-entered.

## Bouncing Balls

[Implementation](../src/FastLEDAnimations/BouncingBalls.cpp)

Five balls fall in fixed columns, starting above the top of the display.
Their vertical motion uses constant downward acceleration with a ten-
millisecond physics step. At y = 0, the downward velocity is inverted
and multiplied by a randomized damping factor (0.80–0.89). Their predicted
next bounce height is v²/(2g); if it drops below two pixels, the ball is
respawned above the screen with a new color and damping.

A 3 × 2 apparent footprint is drawn with **subpixel blending**: for
fractional y, the middle row is full intensity and the two outer rows
receive complementary brightness fractions. This makes the motion appear
smoother and the balls rounder behind a moderately spaced diffuser.
Rendering has a nominal 16 ms period and uses the clipping helper in
FastLEDAnimation because spawning above the top is intentional.

![Subpixel ball blending](images/BallSubpixel.svg)
