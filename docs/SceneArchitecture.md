# PixelPanel Scene Architecture

[Back to documentation roadmap](../README.md#documentation-roadmap)

## Scene Architecture

I wanted to display a wide variety of scenes on the PixelPanel including animations of physical
things like water, fire, rolling marbles, and fireworks as well as purely artistic/algorithm generated
color animations.  Some of the scenes can accept gesture and pose (roll and pitch) control to alter the 
looks of the scene or trigger effects.  Additionally, I wanted to include some simple, wand-based, games.
 
Given the diversity in the scene requirements, and to keep main.cpp from exploding with
conditionals and state machines,  each scene needed to control its own rendering algorithms, 
gesture/pose use, timing, etc.   

To keep the interface streamlined a Scene base-class was created 
that defines the basic methods that could be used by each derived class for the specific scenes/games.
These base methods can be seen in [Scene.h](../include/Scene.h).   Scenes override only the methods
they need.

When the loop() in main.cpp reads a new wand-packet, it simply passes gesture, pose, click data to
the panelController which in turn passes this to the current active scene.  Then main asks the Scene 
to render the next frame and then calls the PixelOutput class to stream it to the LEDs.  The active scene
decides what to do with the gesture/pose/click information, handles all the rendering computations and 
loads the framebuffer.   Main.cpp and the panelController don't need to keep track of anything other than
which Scene is the activeScene to interact with.

### FastLED Ambient Animations
The FastLED library is used for some of the animations.  These are called Ambient Animations since,
unlike the other scene animations, these animations generally do not accept user pose/gesture input
to control special effects. 

These animations are all controlled by the FastLEDScene class 
however each individual FastLED animation is defined in its own class and instantiated by FastLEDScene.
FastLEDScene maintains an active animation pointer to the currently rendering animation.  The FastLED
animations render to a local FastLED framebuffer which is copied to the main PixelPanel framebuffer once
 the frame is rendered.   Each of the FastLED animation class .h/.cpp files is defined in PixelPanel->src->FastLEDAnimations.

To advance to the next FastLED animation, the user does a singleClick on the wand.  DoubleClick exits the 
fastLED animations and returns to the main menu.

## Notable Items

- The activeScene pointer is deactivated (set to null) when we are rendering the menu.  This allows the 
next Scene to be entered freshly when transitioning from menu to a Scene.

- The "Ambient Mode" that the PixelPanel boots into on startup is actually just looping through the
 FastLED animations set with a display time of AUTO_ROTATE_PERIOD_MS each.