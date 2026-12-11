#pragma once
#include "FastLEDAnimation.h"

class FastLEDNoise : public FastLEDAnimation {
public:
    explicit FastLEDNoise(CRGB (&buffer)[NUM_LEDS]) : FastLEDAnimation(buffer) {}
    void update() override;
    int preferredDiffuserPosition() const override { return 70; }
};
