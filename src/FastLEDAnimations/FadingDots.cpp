

// Random colored dots spawned across the screen that fade to black

#include "FadingDots.h"

void FadingDots::begin() {
    lastUpdateMs_ = millis();
}

void FadingDots::update() {

    const uint32_t now = millis();
    if (now - lastUpdateMs_ < UPDATE_PERIOD_MS)
        return;

    lastUpdateMs_ += UPDATE_PERIOD_MS; 

    fadeToBlackBy(leds, NUM_LEDS, 10);
    if (random8() < 80) {
        int pos = random16(NUM_LEDS);
        leds[pos] = CHSV(random8(), 255, 255);
    }
}