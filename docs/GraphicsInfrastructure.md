# PixelPanel Graphics Infrastructure

[Back to documentation roadmap](../README.md#documentation-roadmap)

## Graphics Infrastructure

### Panel Physical/Logical Layout
The LED panel contains 900 pixels and is constructed as 
five, 180 pixel strips.  It is addressed logically as a 
30 x 30 panel with the PixelOutput class handling the 
decoding and streaming of the framebuffer to the LEDs. 
The coordinate convention is 0,0 in the lower-left and 
29,29 in the upper-right.   Each framebuffer "pixel" is 
a structure with three eight-bit values (RGB).

- Add a picture here showing the five RMT strips, serpentine 
structure, physical layout.

### Rendering/Display
Main.cpp sets up a pointer to the current active scene then 
calls the render() method for that scene via the PanelController->Scene interface.  Pixels are written into the framebuffer by the scene.  The main.cpp loop() then calls 
the PixelOutput show() method to transfer the framebuffer to 
the LEDs.  

Rendering frame rate is determined by the complexity of the
scene.  Measured frame rates for the current animations range
from ~20fps for the most complex ReflectingPondScene to ~60fps for the simpler scenes.
 
### Sprite Rendering
One scene uses sprite rendering to fill in background/foreground objects onto a framebuffer as given 
locations.  Separate sprite buffers are created for each object in 
[SpriteTypes.h](../include/SpriteTypes.h). Currently there are character sprites, for animating 
stick-figure characters, and background sprites, for forrest objects (trees, rocks).  The sprite 
buffers are filled then a graphicsPrimitives method: drawSprite() is called to write the sprites 
into the framebuffer.  The sprites have a natural layer behavior where pixels of earlier drawn
sprites will be overwritten by any overlapping pixels of later drawn sprites.

### Local Graphics Library
The PixelPanel uses a local graphics library, originally developed for the POV_Sphere 
project.  This library includes graphicPrimitives for drawing pixels, lines, circles,
rectangles, text, etc.  It also has classes that build on those primitives creating 
composite shapes and animations (shooting stars, fireworks).  This local graphics
library lives at: MyLibraries/MyGraphics/src and has been checked into, and tagged, 
in my git repository at: https://github.com/dfreitas-git/MyLibraries.  
Currently we symlink to the directory where we have checked out those files.  This
is done in the [platformio.ini](../platformio.ini) file in 
the lib_deps section.

Instances of these classes are created in main.cpp.

## Notable Items

- My local graphics library is symlinked in the platformio.ini file.  This was mainly to keep 
development quicker.  Essentially the PixelPanel was using a "latest" pointer since I could 
make a MyGraphics edit and PixelPanel would see it without having to update and lib_deps version.
At some point I will convert PixelPanel to use an actual version of the MyGraphics code so that
subsequent MyGraphics edits don't break a released PixelPanel.

- When using sprites you need to remember to clear any areas written by a sprite before moving the sprite
to a new location else you will have the old sprite location pixels still rendered unless the entire
framebuffer is cleared between sprite moves.