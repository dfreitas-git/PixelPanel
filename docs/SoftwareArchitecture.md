# PixelPanel Software Architecture

[Back to documentation roadmap](../README.md#documentation-roadmap)

## Design philosophy

The application is organized around a small coordinator and classes with
well-defined responsibilities. Most objects are instantiated at file scope in
[main.cpp](../src/main.cpp), including every scene and game. Only one scene
is active at a time. The objects and their state remain allocated for the
lifetime of the firmware; activation is not allocation.

This makes it straightforward to add a scene without adding scene-specific
conditions to the main loop. The shared [Scene interface](../include/Scene.h)
lets the controller call scene-specific code through a `Scene*`. See
[Scene architecture](SceneArchitecture.md) for the lifecycle.

![Software component and data flow](images/SoftwareFlow.svg)

| Component | Responsibility |
| --- | --- |
| [main.cpp](../src/main.cpp) | Initialize hardware, register scenes, route input, apply menu actions, request rendering and LED updates. |
| [PanelRadio](../src/PanelRadio.cpp) | Receive ESP-NOW packets, queue validated messages, reject duplicate/stale gesture events. |
| [PanelMenu](../src/PanelMenu.cpp) | Maintain menu page, list/value/scene view, highlight, pitch navigation and text rendering. Return `MenuAction` requests. |
| [PanelController](../src/PanelController.cpp) | Register scenes/games, maintain one active scene pointer, forward input and render requests, combine brightness controls and store diffuser offset. |
| [PixelFramebuffer](../include/PixelFramebuffer.h) | Shared logical Cartesian RGB image. |
| [PixelOutput](../src/PixelOutput.cpp) | Map RGB image to five GRB streams, scale brightness, start and wait for RMT transmissions. |
| [Diffuser](../src/Diffuser.cpp) | Sample minimum-spacing pot, clamp requested position, send calibrated servo PWM values. |
| [Scene](../include/Scene.h) and derived classes | Own the animation/game state, update/render the scene and interpret its input. |
| MyGraphics / FastLED | Graphics primitives, shared particle/composite animations and effects. |

## Startup and recurring loop

`setup()` initializes serial, diffuser controller, ESP-NOW and RMT, registers
11 scenes and three games, and selects Ambient mode if enabled by
`BOOT_IN_AMBIENT_MODE`. Fatal radio or RMT initialization failures stop startup
with a serial diagnostic. A black frame is sent before normal looping.

![Main loop flow](images/MainLoop.svg)

The loop is cooperative: there is no dedicated application rendering or LED
writer task in this version. The Arduino loop drains the radio queue, renders
the menu or scene, computes the diffuser request and calls `PixelOutput::show()`.
The two ADC controls are sampled about every 200 ms. A scene may skip an
update until its own timer is due; the main loop still transmits the current
framebuffer. Consequently loop frequency, new-image frequency and LED refresh
frequency are not necessarily the same.

### Radio boundary

`PanelRadio::OnDataRecv()` runs in the ESP-NOW callback context, independently
of the Arduino loop. It checks packet length, magic and protocol version,
copies the incoming bytes, and makes a nonblocking send to a FreeRTOS queue
with eight entries. A full queue drops the arriving packet (the current code
does not count drops). The callback does not modify the framebuffer, menu
or active scene.

The main loop drains that queue in FIFO order. For each packet,
`processPacket()` resets its event-sequence tracking when the wand's
`sessionId` changes. Sequence 0, `None`, the immediately repeated event
sequence, or event age greater than 500 ms produce no new discrete event.
Age is calculated from the two timestamps **in the wand packet**, not from
the unsynchronized local ESP32 clock; it does not measure radio transit or
the time a packet spent in the queue.

In normal operation the packet's pose is routed even if no new gesture
event was accepted. Button events use the same sequence mechanism as
thrusts/swipes, but the main loop handles the menu transitions first.
An active game receives the same pose/gesture interface as an animation.
Ambient mode bypasses normal routing and responds only to double-click.

The current radio peer is configured without ESP-NOW encryption; the receive
callback validates the packet format but does not compare the sender MAC.
See [Testing and lessons learned](TestingAndLessons.md) for debugging guidance.

## Timing and framebuffer ownership

There is one logical panel framebuffer. Main, the menu and scenes use it
sequentially; there is no application-level double-buffer swap or cross-core
ownership handoff in the supplied firmware. PixelOutput creates separate
packed output buffers for the RMT drivers, then waits for every transfer to
finish before returning. The radio queue is the principal application
boundary between asynchronous input and sequential rendering.

The main loop clears the image on a menu-to-scene or scene-to-menu transition.
The individual renderer is responsible for its own frame clearing or
intentional persistence (trails/fading). Most simple effects are fast enough
that parallelizing application logic would have little benefit; the complex
pond renderer is the main workload to profile.

For game and animation timing, prefer unsigned elapsed-time subtraction
(`now - lastMs`) and explicitly decide how to handle inactive scenes,
a slow frame and time catch-up. A fixed physics time step is appropriate for
the marble simulations; analytic trajectories can instead evaluate positions
directly from elapsed time.

See [Graphics infrastructure](GraphicsInfrastructure.md#physical-output-and-timing)
for LED transmission details and [Testing and lessons learned](TestingAndLessons.md)
for historical measured loop times.
