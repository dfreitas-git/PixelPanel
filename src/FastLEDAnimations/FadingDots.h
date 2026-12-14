
#pragma once

#include "FastLEDAnimation.h"

class FadingDots : public FastLEDAnimation {

public:
    explicit FadingDots(CRGB (&buffer)[NUM_LEDS]) : FastLEDAnimation(buffer) {}

    void begin() override;
    void update() override;

    int preferredDiffuserPosition() const override {
        return 70;
    }

private:

    static constexpr uint32_t UPDATE_PERIOD_MS = 50;
    uint32_t lastUpdateMs_ = 0;

};