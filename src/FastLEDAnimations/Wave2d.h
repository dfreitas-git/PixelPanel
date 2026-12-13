
#pragma once

#include "FastLEDAnimation.h"
#include "fl/ui/ui.h"
#include "fl/fx/2d/wave.h"

class Wave2d : public FastLEDAnimation {

public:
    explicit Wave2d(CRGB (&buffer)[NUM_LEDS]) : FastLEDAnimation(buffer) {}

    void begin() override;
    void update() override;

    int preferredDiffuserPosition() const override {
        return 70;
    }

private:

    static constexpr uint32_t UPDATE_PERIOD_US = 16000;
    uint32_t lastUpdateUs_ = 0;

    // Original example's default parameters.
    static constexpr float SPEED = 0.18f;
    static constexpr int DAMPENING = 10;
    static constexpr fl::SuperSample SUPER_SAMPLE = fl::SuperSample::SUPER_SAMPLE_2X;

    fl::WaveSimulation2D ws_{WIDTH, HEIGHT, SUPER_SAMPLE};

};
