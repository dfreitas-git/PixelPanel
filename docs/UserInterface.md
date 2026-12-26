# PixelPanel User Interface

[Back to documentation roadmap](../README.md#documentation-roadmap)

## User Interface

The user interface uses the wireless wand's pose and buttonClicks to navigate a multi-level menu system
displayed on the PixelPanel.  The PixelPanel is only large enough to display four lines, each with five
characters.  The active menu item is displayed in green, with the other lines display in white.

The wand pitch control scrolls the current menu item up or down.  If there are more than four lines
in a given menu, a sliding window of four lines is used.  A menu marker of two-dots is displayed at
the top or the bottom of the display if there are off-screen menu lines. 

To move up/down by one line, pitch the wand up/down then back to neutral (zero degree pitch).
Holding the wand pitched up or down continuously for greater than one second will cause the scrolling to 
continue automatically.  Scrolling speed may be increased by pitching the wand up/down by greater than 
45 degrees.  Return to neutral pitch to stop scrolling.
 
The wand has one push-button switch.  This button can be singleClicked or doubleClicked.  SingleClick
selects the current item, or pushes into a sub-menu if one exists.  DoubleClick pops back up one level
in the menu.   Double clicking from the top level menu screen puts the PixelPanel into 
["Ambient Mode"](./SoftwareArchitecture.md#notable-items).

The user interface also includes two hardware potentiometers that control diffuser minimum-space
and LED brightness.  The diffuser minimum-space control is intended to set the closest distance that 
the diffuser can move toward the LEDs.  A scene may choose to increase the distance using its
preferredDiffuserPosition() method.  The LED brightness control sets the maximum brightness the panel
will display.  It is intended to be used as a global brightness control that affects all scenes.

The PanelMenu class handles the main menu navigation, page scrolling, pushing/popping, menu-page selection.

The PanelController class handles actual scene/game selection, setting software controlled diffuser 
distance and LED brightness, passing singleClick, gesture-events and render-requests to the activeScene.  
It is also where the arrays of pointers to the scene and game objects lives.

 
## Notable Items

- The PixelPanel diffuser is automatically adjusted back to minimum distance for displaying clear text
 then will return to the scene specified distance once returning to the scene animation.

- The diffuser and LED brightness have a hierarchy of controls - The highest priority is the hardware
potentiometers, which set global limits, then each scene may set its preferred 
diffuser-distance/brightness-level.  A good way to experiment with the diffuser setting for a scene is
to set  the scene's preferredDiffuserPosition() to 0, then you can use the potentiometer to vary the 
diffuser from minimum to maximum to see what setting looks the best, then go back and update the 
preferredDiffuserPosition() to that setting.

- Some scenes/games accept pitch/roll pose and gestures (swipe/thrustIn/Out) as controls to modify 
the scene behavior or get user input.  For example, the thrustIn is used in pond scene to start a ripple
in the water whereas a "swipe" gesture creates a streak of bubbles across the water.   Roll left/right,
and pitch up/down, in the PixelMarble game, tilts the virtual table affecting the direction of the
rolling marbles.