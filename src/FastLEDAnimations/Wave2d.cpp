
// Adapted from the supplied FastLED example: Wave2d
// Author: Stefan Petrick

#include "Wave2d.h"

void Wave2d::begin() {
    ws_.setXCylindrical(true);
    ws_.setSpeed(SPEED);
    ws_.setDampening(DAMPENING);
    ws_.setHalfDuplex(true);
    ws_.setStencil(fl::LaplacianStencil::FivePoint);
    lastUpdateUs_ = micros();
}

void Wave2d::update() {

   const uint32_t now = micros();

    if (now - lastUpdateUs_ < UPDATE_PERIOD_US)
        return;
    
    lastUpdateUs_ += UPDATE_PERIOD_US; 

    EVERY_N_MILLISECONDS(400) {
        ws_.setf(random(WIDTH), random(HEIGHT), 1);
    }

    ws_.update();
    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            uint8_t value8 = ws_.getu8(x, y);
            leds[XY(WIDTH - 1 - x, HEIGHT - 1 - y)] = fl::CRGB(0, 0, value8);
        }
    }
}