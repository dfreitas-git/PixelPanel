
// Adapted from the supplied FastLED example: FlowField
//
/// Concept by Stefan Petrick. Emitters inject color onto a float-precision 2D
/// grid, then a noise-driven flow field advects (transports) those colors with
/// bilinear interpolation, creating emergent fluid-like patterns.
///
/// Original C++ implementation by 4wheeljive (ColorTrails project).
/// Distilled into a self-contained FastLED example.
///
// UIDescription: Flow field visualization with noise-driven advection, creating
// fluid-like patterns from color emitters.

#include "FlowField.h"

void FlowField::begin() {

    fx_.setFlowSpeedX(FLOW_SPEED_X);
    fx_.setFlowAmplitudeX(FLOW_AMP_X);
    fx_.setNoiseFrequencyX(FLOW_FREQ_X);

    fx_.setFlowSpeedY(FLOW_SPEED_Y);
    fx_.setFlowAmplitudeY(FLOW_AMP_Y);
    fx_.setNoiseFrequencyY(FLOW_FREQ_Y);

    fx_.setEndpointSpeed(END_POINT_SPEED);
    fx_.setColorShift(COLOR_SHIFT);
    fx_.setPersistence(PERSISTENCE);
    fx_.setFlowShift(FLOW_SHIFT);

    fx_.setDotCount(NUM_DOTS);
    fx_.setEmitterMode(EMITTER_MODE);
    fx_.setShowFlowVectors(SHOW_FLOW_VECTORS);
}

// thrustIn or thrustOut
//  punchStart_ = millis();
//  punching_ = true;
void FlowField::punch() {
    uint32_t now = millis();
    if (punching_ && now - punchStart_ < PUNCH_DURATION) {
        // 50% X axis, 50% Y axis; random position; random sign
        bool pickX = random8() < 128;
        float sign = (random8() < 128) ? 1.0f : -1.0f;
        if (pickX) {
            float cx = random8(0, fx_.getWidth());
            float w = fx_.getWidth() * 0.4f;
            fx_.noisePunchX(cx, w, sign);
        } else {
            float cy = random8(0, fx_.getHeight());
            float h = fx_.getHeight() * 0.4f;
            fx_.noisePunchY(cy, h, sign);
        }
    } else {
        punching_ = false;
    }
}

void FlowField::update() {
    fl::Fx::DrawContext ctx(millis(), leds);
    if(punching_) {
        punch();
    }
    fx_.draw(ctx);
}