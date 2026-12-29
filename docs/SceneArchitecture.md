# PixelPanel Scene Architecture

[Back to documentation roadmap](../README.md#documentation-roadmap)

## Why use a base class?

The range of scenes was intentionally broad: water, fireworks, rolling
marbles, sprite animations, abstract color effects and interactive games.
Putting all their algorithms and input routing in main.cpp would make
the coordinator difficult to understand and extend.

The common `Scene` base class lets an animation or game implement the
same interface independently. This is primarily about **polymorphism
(unifying the caller's interface)**, rather than sharing large amounts
of implementation. Main can ask the active scene to render, and the
scene decides how. It does not need to know its concrete C++ type.

![Scene hierarchy and object ownership](images/SceneHierarchy.svg)

### Interface and lifecycle

| Virtual method | Responsibility |
| --- | --- |
| `name() const` | Required; short menu name, at most five characters. |
| `begin()` | Optional; initialize/reset per-entry state and timers. |
| `processPose(packet)` | Optional; accept continuous pose and store scene-specific parameters. |
| `processGesture(event)` | Optional; respond to a new discrete non-button gesture. |
| `onSingleClick()` | Optional; change mode, restart game, change board, etc. |
| `render(framebuffer)` | Required; update animation/game as appropriate and draw image. |
| `preferredDiffuserPosition() const` | Optional; request optical blur (0–100, default 0). |

`name()` and `render()` are pure virtual; every concrete scene must
implement them. Other methods have default implementations. A derived scene
need not override input functions it does not use.

Main constructs all scenes statically, registers pointers with
`PanelController` (separate scene/game lists), and selects an item via the
controller. Selecting a different scene sets `activeScene` and invokes its
`begin()`. On exit, `deactivateScene()` clears the pointer. Returning to the
same item from the menu therefore calls `begin()` again; it does not
construct another object. There is no explicit end/exit hook. State that
should survive re-entry (e.g. a best score) must deliberately be left intact.

The main loop calls render repeatedly. Many scenes use their own millis()
timers, separate update/render intervals and/or fixed-stepped physics.
Because scenes are not active all the time, reset the relevant clocks in
`begin()` and clear/reinitialize state deliberately. The framebuffer remains
shared; a renderer must decide whether to clear or intentionally reuse its image.

## Adding a scene or game

1. Create `include/MyScene.h` and `src/MyScene.cpp`. Derive from `Scene`.
2. Implement the required methods and override only the other methods you need.
   Put useful tuning constants in the class header; keep implementation-only
   lookup tables private to the translation unit where appropriate.
3. Use the logical framebuffer and the shared graphics primitives for rendering.
   Reset entry timers in `begin()`; keep fixed update intervals independent
   of main-loop throughput where appropriate.
4. In [main.cpp](../src/main.cpp), include the header, instantiate one object
   alongside the existing scenes and register it in `setup()` with
   `addScene()` or `addGames()`.
5. Check capacities in [PanelController.h](../include/PanelController.h)
   (currently 15 scenes and five games). The menu discovers names from the
   registered objects, so it normally needs no new item-specific logic.
6. Test menu entry/exit, repeat entry, gesture/pose behavior, bounds and
   performance on the panel. Update the [scene catalog](ScenesAndGames.md).

## FastLED Ambient animations

`FastLEDScene` is one normal `Scene`, but internally it uses another
polymorphic interface, `FastLEDAnimation`. Each effect gets a reference to
one common CRGB buffer owned by FastLEDScene, and implements `update()`,
optionally `begin()`, gesture processing and its own preferred diffuser
position.  We chose to render to FastLED's existing pixel buffer and
then copy/map it to our own framebuffer in order to use the FastLED 
library methods as-is.   Otherwise we would have had to fork/modify
their code to write to our framebuffer directly.  We had sufficient 
RAM remaining, and the copy overhead did not reduce our rendering 
fps rate significantly, so there was no issue maintaining both.

![FastLED integration](images/FastLEDFlow.svg)

On scene entry, the first effect is selected, the buffer is cleared and
the effect's `begin()` is called. On advancing, the next effect is selected
cyclically and initialized. The current effect's colors are copied into the
panel framebuffer each main-loop render, including when its internal update
timer has not elapsed. Physical output is still handled by PixelOutput.

Two entry paths use this same object:

- **Ambient mode:** set auto-rotate, start at Bouncing Balls, advance nominally
  every 60 seconds. The app ignores pose, single-click and gestures.
- **SCENE → F.LED:** auto-rotate is off; single-click advances to the next
  effect. FastLEDScene passes non-button gestures to the effect
  (currently FlowField uses ThrustIn).

To add an effect, create a class in `src/FastLEDAnimations/` deriving from
`FastLEDAnimation`, construct it with the shared CRGB array, and add it
to the effect pointer array in [FastLEDScene.h](../include/FastLEDScene.h).
Check the array extent, initialize clocks and bound-check any moving
coordinates. Use the existing protected `setPixel()` helper for clipping.
There is no call to `FastLED.show()`: the panel's output architecture
is independent of the library's hardware driver.
