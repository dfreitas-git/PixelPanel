# PixelPanel documentation review — December 26, 2026

This is the companion review memo for the revised documentation package.
It is outside the PixelPanel project tree so it need not become permanent
project documentation. The proposed firmware changes below are **notes only**.
No C++ source/header, PlatformIO configuration or existing Python algorithm
script was changed. All original build photographs and the schematic are
preserved. macOS .DS_Store metadata is omitted.

## What changed in the documentation

- Retained the original README roadmap and six documentation topics.
  Corrected technical descriptions against the supplied implementation.
- Added **Algorithms.md** for the more involved animation algorithms and
  game state machines, and **TestingAndLessons.md** for bring-up,
  troubleshooting and the development measurements/design lessons.
- Added 13 SVG diagrams including the physical five-channel mapping.
  All are local assets that render in Markdown and can be regenerated
  using the Python/Graphviz sources under docs/diagrams.
- Corrected the case-sensitive hardware image/schematic paths, added the
  existing exposed LED photograph to the hardware section, and updated the
  two Python script README files.
- Distinguished current firmware values from historical performance
  observations; the latter are from our development discussions rather
  than newly repeated measurements.
- Preserved the current source tree, including older code comments and
  unmodified firmware behavior.

## As-built hardware / release details to confirm

1. **Supply ratings and battery description.** The previous top README
   said 5 V @ 10 A while Hardware.md described a 100 W supply; 100 W at
   5 V is 20 A. The battery was described as 60 V / 5 Ah in the README
   and as a nominal 56 V tool battery during development. Confirm actual
   supply and buck-converter ratings, battery label and whether the
   claimed ~8 h panel runtime was measured or planned. The revised
   hardware document does not certify current limiting or state that
   overload is harmless.
2. **Power wiring.** Confirm as-built bus-wire gauge, injection wire
   gauge, battery protection/fuse placement and rating, connector
   ratings, and servo power routing. The supplied schematic image is
   marked page 1 of 2 and does not document all high-current wiring.
   Consider adding an updated power-distribution schematic or drawing
   based on the actual build (not inferred from firmware).
3. **Exact revision.** The platform and FastLED versions are pinned;
   the Adafruit caret version is not exact and MyLibraries follows
   the adjacent checkout. The supplied archive includes neither the
   libraries nor a Git tag identifying this exact firmware snapshot.
   Add firmware release tag/commit and exact dependent library versions
   to the README once known. Verify protocol version in the shared
   header; the original README said v4, but that header was not included.

## Code review observations

Suggested order: fix or verify correctness items first, then robustness
and cleanup. The point is to make future maintenance easier, not to
change working visual behaviors just for stylistic reasons.

### Higher priority — potential functional issues

| Location | Observation and suggested check |
| --- | --- |
| src/ArchimedeanSpiralScene.cpp, updateAnimation() | ccpIndex_ is incremented twice consecutively on every accepted timer step. If intentional (faster fill), replace with one explicit increment of the desired size and comment it. Otherwise remove the duplicate. |
| src/CollidingPixelsScene.cpp, setupRound(), round 9 | Stored collisionTimeMs = 1446 but the two current paths are ~5.066 pixels apart then (outside even the 25-point threshold). Running the supplied curves script finds no encounter within 0.15 pixels; the closest approach is ~1.666 pixels at 1250.20 ms, so this level cannot yield 100 or 75 points with these paths in continuous coordinates. It remains possible to score 50 points at the closest approach. Re-design or revalidate this round and update the collision deadline. |
| src/PanelRadio.cpp, OnDataRecv() | xQueueSend(..., 0) can fail silently when the eight-entry queue is full. Consider maintaining accepted/dropped counters for debugging heavier scenes and validating sender MAC against peerMac if only the paired wand should control the panel. A MAC check is not authentication, and the link is presently unencrypted. |
| src/PixelOutput.cpp, show() | Output buffers are safe from reuse because the code waits for all transmissions. The WS2812 latch/reset interval is not explicitly scheduled here; if loop/output is sped up, verify the low interval at all five outputs using the existing scope test points and the actual strip specification. |
| src/MarshmallowRoastScene.cpp, updateBurned() | Result is reached only after the burned marshmallow is lifted to DROP_HEIGHT (20), falls and emits sparks; it will stay burning indefinitely if the player never lifts the wand. If that's intentional, keep the new explanation; otherwise consider a timeout. |
| src/CollidingPixelsScene.cpp, onSingleClick() | Retry expiry is applied by render(), not checked in the click handler. A click dequeued after RETRY_MS but before the next render can still restart that level. If the exact deadline matters, compare the state timestamp inside the handler. |

For round 9 the existing script was run from the PixelPanel project:

```sh
python3 scripts/colliding_pixels_curves.py \
  --a 2 2 --target-a 29 29 --duration-a 3000 --sine-a 7 4 \
  --b 29 2 --target-b 0 15 --duration-b 3000
```

It reported zero encounters at tolerance 0.15 px and closest approach
1250.20 ms / 1.6663 px. A host-side reproduction of the trajectory equations
found the following separations at the recorded collision times for all
15 rounds. Rounds 10, 12–14 are close approaches, not mathematically exact
intersections; all are within the 100-point threshold.

| Round | Separation (px) |
| ---: | ---: |
| 1–8 | 0.000 each |
| 9 | 5.066 |
| 10 | 0.035 |
| 11 | 0.000 |
| 12 | 0.033 |
| 13 | 0.118 |
| 14 | 0.206 |
| 15 | 0.000 |

These calculations model the analytic trajectories, not wand latency
or rounded LED positions. They do not validate every earlier approach
on each round; that's part of play-testing.

### Behavior worth deciding explicitly

- **Score retention:** BUMPR best score survives scene exit/re-entry;
  ROAST and MAZE reset best in begin(), and MAZE resets on changing
  levels. The previous docs said all were retained for the powered-on
  lifetime. I documented actual behavior rather than harmonizing it;
  decide which is preferable.
- **Entry state:** Scene::begin() is optional, but static scene objects
  survive deactivation. ArchimedeanSpiralScene and OscilloscopeScene
  carry state into re-entry; ReflectingPondScene::begin() sets render
  parameters but does not explicitly clear its skip/bubble state or
  ripple buffer. Some elapsed-timer effects can continue or expire
  across an exit. Determine which settings should persist and which
  animation state should be reset. FlowField and Wave2d may also
  retain internal effect state (would need library inspection/testing).
- **Radio loss:** normal scenes keep their last pose-controlled settings
  when packets stop arriving. If that is undesirable for games requiring
  ongoing tilt, add a last-receive timeout and define scene-neutral behavior.
  Keep distinction between packet freshness and event age.
- **Roast time:** the ignition check follows the 100% doneness check,
  so if both become true on one update the success condition wins.
  Check whether this is the intended rule.
- **Scene transition clearing:** main clears on menu/running transitions,
  not every possible scene-to-scene change. This is appropriate for
  the present navigation, but preserve the rule when adding new
  transitions; renderers that skip initial frames may need explicit
  initialization.

### Robustness and timer considerations

- The capped catch-up loop and early return after reset in BeeScene
  are good patterns. Similar uncapped while loops in PixelMarblesScene,
  MarbleMazeScene and BouncingBalls may cause long stalls after a
  significant time backlog; consider consistently limiting catch-up.
- MarshmallowRoastScene::updateFlare() compares now >= nextFlareMs_,
  unlike the unsigned elapsed time patterns elsewhere. It is vulnerable
  to millis() rollover. The application may rarely operate continuously
  that long, but an elapsed-time or signed deadline comparison would
  make this consistent.
- PanelRadio uses only equality with lastEventSequence to dedupe the
  immediate repeat. It does not reject reordered older sequence values.
  If repeated/reordered events are observed, consider a wrap-aware
  ordering policy; document session-reset semantics.
- Diffuser::begin() returns true unconditionally; main ignores its
  result. If you want a meaningful bring-up diagnostic, propagate
  driver initialization failure and define appropriate behavior if
  the servo driver is absent (subject to the installed library API).
- PanelController::addScene()/addGames() silently ignore registrations
  beyond capacity. A boolean return or serial diagnostic would make
  adding the 16th scene or sixth game less surprising.

### Lower priority cleanup

- PanelRadio.h still exposes getPacket() / panelPacket, but the queue
  path never updates panelPacket. This looks like leftover pre-queue
  code. initialized is assigned but not read. Parameter/comment names
  refer to panelMac/PixelPanel peer even though the panel is using
  WAND_MAC. Remove or rename after checking callers.
- PanelController::setActiveScene() and setActiveGames() have identical
  bodies. They can use a single common activation routine because games
  derive from Scene too. Keeping two registration lists for menus is useful.
- FastLEDScene takes a GraphicsAnimations& constructor parameter but
  does not use it. A parameterless constructor would make the independence
  of the two graphics systems clearer. FastLEDAnimation also includes
  graphicsAnimations.h unnecessarily if no dependent code needs it.
- src/PanelMenu.cpp calls SETUP and TEST item lists placeholders even
  though both are implemented; there are excessive blank lines and
  several obsolete comments elsewhere. main.cpp's opening instructions
  for adding a scene imply all effects require editing GraphicsAnimations;
  the new scene architecture page supersedes that.
- src/main.cpp: the heap printf has two conversion specifiers but three
  arguments; ESP.getMaxAllocHeap() is passed but not shown. Either print
  the third statistic or remove the extra argument.
- src/CollidingPixelsScene.cpp: setupRound() comment says all three
  trajectories meet at the same point; there are two, and targets differ.
  The unused constexpr T in case 8 and verbose duplicated centered-text
  helpers are potential minor cleanup.
- src/Pacman1Scene.cpp still has comments referring to eyeball position
  and blink. Some derived classes override empty input methods although
  the base class no-ops are sufficient. FireworksScene::name() could
  explicitly use override for consistency.
- PixelMarblesScene.h: initialYaw_ appears obsolete after switching to
  roll/pitch; MarbleMazeScene.cpp has an unused local str in renderGameOver().
  BeeScene contains unused scrollDurationMs_, Character::vx/vy and
  drawCentered() (currently never called). Remove only after verifying
  they were not retained for planned extensions.
- MarshmallowRoastScene.h: FLARE_DURATION_MS and FLARE_RECOVERY_MS
  duplicate the intent of the local RISE/HOLD/FALL_MS constants but are
  not used in updateFlare(). Centralizing tuneable values in the header
  would fit your usual organization.
- Some includes (e.g. PanelController.h from PixelOutput.h) appear unnecessary.
  Use compile checks when removing them because transitive includes may
  be supplying dependencies. The local MyLibraries headers are not in
  this archive.

## Verification performed

- Reviewed all panel classes and FastLED effect implementations against
  the rewritten documentation.
- Checked local Markdown links and heading anchors with a script,
  including exact filename case, and parsed all newly generated SVGs.
- Rendered diagram previews for visual inspection.
- Ran both supplied Python trajectory design examples successfully.
- Cross-checked all 15 stored collision times using the existing
  Python curve evaluator.
- Verified 900 unique LED mapping positions (five channels × 180)
  from the firmware mapping formula.
- Verified all four registered mazes have 30 rows of 30 legal symbols,
  exactly one start, at least one finish and a four-connected path
  to a finish that avoids walls/holes. Real gameplay is still to be tested.
- Compared archived firmware and Python algorithm scripts with the input
  (no changes).

Limitations: I could not compile the firmware or run the hardware because the
archive does not include the adjacent MyLibraries checkout, there is no
PlatformIO command installed in the review environment, and I cannot
access the physical display. These are source-level and host-side checks,
not a substitute for your target build/run and mechanical/electrical review.
