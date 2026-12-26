# PixelPanel Software Architecture

[Back to documentation roadmap](../README.md#documentation-roadmap)

## PixelPanel Modules and Design Philosophy

The PixelPanel software consists of the top-level `main.cpp` and classes for
radio communication, Menu interface, FastLED interface, diffuser control, and scene animation.

Main.cpp is mainly a high level manager.  It registers scenes, sets a currentScene pointer, 
manages if we are in a scene or menu mode, polls the radio for wand packets, calls panelController
methods to process pose, gesture events, passing them to the active scene or menu, then initiates 
rendering to the framebuffer and finally calls for the framebuffer to be streamed to the LEDs (via
the ESP32 RMT capability). 

Classes in this code were not written with the intention of having multiple instances instantiated,
rather they are used to separate and organize areas of responsibility and define a common interface
for sending wand packet information to a wide range of scenes (menus, animations, games).
All scene objects are statically allocated at startup in main.cpp even though only one scene is 
active at any given time.  Memory was not an issue so dynamic memory allocation was not necessary.

The scenes use a base-class ([Scene.h](../include/Scene.h)) to define the interface and each scene 
animation is a derived class that implements specific graphics updating, rendering, diffuser control,
etc.  This allows main.cpp to simply maintain pointers to the current scene without having to 
worry about the scene specifics.  When main.cpp asks to render the scene, the active scene's
render() method is called and that scene handles generating/updating the framebuffer.
Similarly, when the wand sends a packet, say, indicating a singleClick,  the main loop can simply pass
that to the panelController which then gets sent to the currently active scene's onSingleClick() method.
Scene.h declares an onSingleClick method, but the derived class defines exactly what the onSingleClick
will do for that particular scene.  Other scenes may do something completely different or not even 
take any action.  With the exception of the render() method (which is a pure virtual function and must 
be defined in the derived class), the other base class methods may be overridden but don't have to be 
defined if they aren't needed.

The basic action of the main loop() is to poll the different services (diffuser updating, brightness
control, radio-packet receiving),  and request necessary actions (setting diffuser,  menu updates,
rendering updates, LED updates).  The main loop sends these requests to the appropriate class using
that classes public interface methods.
 
## Notable Items

- The PixelPanel initially boots up into "Ambient Mode", where animations from the FastLedScene are 
cycled through automatically.  This does not require the use of the wand and is intended for use 
where the PixelPanel is used non-interactively.   A double click of the wand button toggles the 
PixelPanel back into the top-level menu mode. 

- A common framebuffer object is shared by all the scenes.  This framebuffer is defined in the PixelFramebuffer class and instantiated in main.cpp.  Each scene should initialize the framebuffer
before use to clear any remnants from the previous scene rendering.

- The PixelPanel classes make use of public graphics libraries like FastLED, as well as my own local
graphics primitives/animation library (located in MyLibraries/MyGraphics/src);