# PixelPanel User Interface

[Back to documentation roadmap](../README.md#documentation-roadmap)

## Quick start

1. Power the panel. It starts automatically rotating through Ambient animations.
2. With the wand powered and linked, double-click the button to display the main menu.
3. Tilt the wand (pitch) up or down, then return toward horizontal to move
   the green highlight. Single-click to enter the highlighted item.
4. Use the controls described in [Scenes and games](ScenesAndGames.md).
5. Double-click to return to the previous menu. Double-click on the main menu
   to return to Ambient mode.

![Mode transitions](images/Navigation.svg)

The four main menu labels are `SCENE`, `GAMES`, `SETUP` and `TEST`. Each
opens a list. Selecting a scene, game or test runs that item; selecting
a SETUP item opens a numeric value editor. Double-click returns from
an active item or editor to its list, then from the list to the main menu.

## Navigation and display

The original display font uses six columns per character and seven rows per
line, allowing five characters per line and four lines. The selected item is
green; other items are dim white. Two green dots at the top or bottom
indicate additional items outside the four-row visible window. Lists wrap
at their ends. Menu navigation uses pitch only; roll has no effect.

| Action | Current firmware response |
| --- | --- |
| Return near neutral (within 15°) after entry or release | Arm navigation for a new movement |
| Pitch past 20° | One step up/down |
| Keep pitch engaged for 1 second | Begin repeating |
| Continue to hold | One step every 300 ms |
| Hold beyond 45° after repeat starts | One step every 100 ms |
| Return toward neutral | Stop repeating |
| Single-click in a list | Enter item |
| Double-click in an editor or running scene | Return to its list |

The two thresholds implement **hysteresis**: motion must pass 20° to start
and return within 15° to release. A direction reversal without first
returning to neutral requires rearming. This prevents menu chatter due to
small pose fluctuations. Navigation is reset after entering or leaving a view,
so a tilted wand does not immediately scroll the newly selected list.
These values are in [PanelMenu.h](../include/PanelMenu.h).

## Brightness and diffuser

The two physical potentiometers and two SETUP menu values have different
roles. All settings are percentages (not measured light output or millimeters).

| Control | Meaning |
| --- | --- |
| Brightness pot | Global maximum RGB scale |
| SETUP → BRITE (0–100) | Additional global maximum RGB scale |
| Diffuser pot | Minimum allowed diffuser spacing |
| SETUP → DIFFO (−100 to +100) | Signed adjustment added to the active scene's preferred spacing |

The effective brightness scale is the **smaller** of the brightness pot
and BRITE setting. `PixelOutput` multiplies each color channel by this
percentage after rendering. Scenes can choose their own RGB values; there
is no separate scene brightness override in the `Scene` interface.

For a running scene:

```text
request = preferredDiffuserPosition() + DIFFO
applied = max(minimum-safe pot, clamp(request, 0, 100))
```

For menus and the value editor the request is zero, so the screen goes to
the pot-defined minimum, ignoring DIFFO. Changes are applied automatically,
including when the preferred setting changes within FastLEDScene.
The diffuser pot has an ADC-change filter (100 counts); redundant I²C
servo writes are avoided. A high minimum-pot setting prevents the scene
from requesting less blur.

To tune the appearance of a scene, set DIFFO to zero and temporarily set its
`preferredDiffuserPosition()` to zero. Sweep the minimum-distance pot and
observe the display; then use the preferred setting that gives the desired
result and restore the pot to the calibrated minimum. This method works
because the physical pot sets a lower bound, not because it overrides the
scene directly.

## Input handoff

`PanelMenu` tracks page/view state and returns `MenuAction` values to
`main.cpp`; it does not manipulate the hardware or select scene objects itself.
The coordinator applies actions through `PanelController`. When a scene
is running, continuous pose and non-button gestures go through the controller
to that scene. A single-click becomes `onSingleClick()`; double-click is
reserved for application navigation.

Ambient mode differs from selecting `F.LED` through the SCENE list:
Ambient mode ignores single-clicks, pose and gestures while rotating
automatically. Manual `F.LED` uses single-click to advance and passes
gestures to the current effect; it does not auto-rotate.
