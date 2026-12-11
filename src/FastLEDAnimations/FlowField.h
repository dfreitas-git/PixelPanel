
#pragma once

#include "FastLEDAnimation.h"
#include "fl/math/xymap.h"
#include "fl/fx/2d/flowfield.h"

class FlowField : public FastLEDAnimation {

public:
    explicit FlowField(CRGB (&buffer)[NUM_LEDS])
        : FastLEDAnimation(buffer) {}

    void begin() override;
    void update() override;

    int preferredDiffuserPosition() const override {
        return 70;
    }

private:
    fl::XYMap xyMap_{WIDTH, HEIGHT, false};

    // Floating-point implementation
    // fl::FlowFieldFloat fx_{xyMap_};

    // Fixed-point implementation
    fl::FlowFieldFP fx_{xyMap_};

    // Original example's default parameters.
    static constexpr float FLOW_SPEED_X = 0.10f;
    static constexpr float FLOW_AMP_X = 1.0f;
    static constexpr float FLOW_FREQ_X = 0.33f;

    static constexpr float FLOW_SPEED_Y = 0.10f;
    static constexpr float FLOW_AMP_Y = 1.0f;
    static constexpr float FLOW_FREQ_Y = 0.32f;

    static constexpr float END_POINT_SPEED = 0.80f;
    static constexpr float COLOR_SHIFT = 0.04f;
    static constexpr float PERSISTENCE = 0.86f;
    static constexpr float FLOW_SHIFT = 1.8f;

    static constexpr int NUM_DOTS = 3;
    static constexpr int EMITTER_MODE = 0;   // 0= "Lissajous", 1= "Dots", 2= "Both"}
    static constexpr bool SHOW_FLOW_VECTORS = false;

    static constexpr int PUNCH_DURATION = 20;  // in mS
    uint32_t punchStart_ = 0;
    bool punching_ = false;

    void punch();
};
