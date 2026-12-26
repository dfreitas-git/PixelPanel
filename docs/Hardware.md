
# PixelPanel Hardware

[Back to documentation roadmap](../README.md#documentation-roadmap)

## Circuit Design

The PixelPanel controller uses a dual-core ESP32 Dev Module to drive a
30 x 30 LED matrix, organized as five-180 LED strips driven via the ESP32 RMT 
interface.  The pixels are addressed as row-0 at the bottom, row-29 at the top,
column-0 at the left, column 29 at the right.  Three-volt to five-volt level shifters 
sit between the 3.3v ESP32 and the 5v LED strips.  Two potentiometers are included
to manually adjust the diffuser panel distance and the LED brightness.  A PCA9685
servo driver board (I2C controlled) is use to control the diffuser screen's
four servo/rack&pinion gearboxes.  The 5v supply terminals are brought out to 
a terminal strip where either an AC supply or battery-buck-converter supply
is connected.  The circuit was simple enough that it was build on a standard
PC-proto board rather than a custom PC-board.

*Panel Controller*
![Alt text](./Images/PanelController.png "PixelPanel Controller")

### Schematics
![Alt text](./Schematics/PixelPanelSchematic.png "PixelPanel Schematic")

## Mechanical design

The PixelPanel is a shallow wooden box, approximately 60cm x 60xm in size,
with a 30x30 grid of WS2812 LEDs mounted in the bottom of the box.  The box
stands vertically with rotating feet at the bottom supporting it.  A narrow 
frame, with a .020" thick white matte acrylic diffuser sheet mounted to it,
slides inside the edges of the box and is mounted to four servo-controlled rack 
and pinon gears (one in each corner).  This allows the diffuser to slide in 
and out adjusting the distance between the LEDs and diffuser to control the 
blurring amount.  

*Rack & Pinion*
![Alt text](./images/RackAndPinion.png "Rack & Pinion")
*Mounted Servos*
![Alt text](./images/MountedServos.png "Mounted Servos")

The tolerances are very tight between the box and frame so Oak hardwood was used
for the frame.  Aluminum was considered, and would have definitely been easier to
work with, and more stable, but it would have changed the esthetic too much
so I decided to stick with the wood.

Appearance covers were 3d printed to tidy up the wiring servo/rack&pinion enclosures
were added to prevent damage from anything accidentally bumping into them. 

*Box and Frame*
![Alt text](./images/BoxAndFrame.png "PixelPanel Box and Frame")
*Front view*
![Alt text](./images/PanelFront.png "PixelPanel Front")
*Rear view*
![Alt text](./images/PanelRear.png "PixelPanel Rear")


## Power supply and Power Routing

The LEDs and ESP32 require a 5v supply.  I wanted the PixelPanel to be portable 
and have a self-powered option for using outdoors.  Each WS2812 can draw a maximum
of 60mA.  With 900 of them that would have required a 270W supply.  By design, none
of my scenes/games display an all white, full-intensity screen but this is definitely
a design constraint since I am only using a 100w supply.  Actual measured power draw
is around 30w.

The supply will current limit at 100w so if a software error ever did create a peak-demand 
display, no physical harm will occur.  The supply is also fused to protect the high-current 
Lion battery driving it.  

To distribute power to the LEDs, solid core 12awg wire was mounted vertically on each side of 
the LEDs and +5/gnd wires were soldered from the strips to the power rails.
![Alt text](./images/PowerRails.png "Power Rail to LED Strip Connections")

## Notable Items

- Initially I had bored holes all around the perimeter of the box as cooling holes that would vent
the cavity between the LEDs and the diffuser screen.  It turned out, however, that the diffuser 
needed to be very close to the LEDs for the minimum diffusion case.   That meant the holes ended up 
being covered by the movable frame.  I ended up drilling holes in the back of the PixelPanel,
horizontally, across the top and bottom to vent the LEDs.   This proved to be adequate, even without
a fan, for the 900 LEDs as the Panel is typically drawing only about 30W and the LEDs are distributed 
over a 60cm x 60cm area.

- Great care must be taken in mounting the diffuser sheet.  Any waves or bulges in the sheet will 
result in an uneven diffusion amount, especially when the diffuser is pulled in tight to the LEDs.

- Allow some adjustability in the servo/Rack&Pinion mount as you need the diffuser frame to clear the 
sides of the box and move smoothly without servo-bind.

- I had to 3d print light blocking plugs for the vent holes in the back of the panel.  These are plugs with offset baffles that block ambient light but allow air to flow through them.  Without these I was
getting backlight sources shining through to the diffuser.