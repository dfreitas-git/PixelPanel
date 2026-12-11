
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
    fx_.setShowFlowVectors(SHOW_FLOW_VECTORS);

    fx_.setEmitterMode(emitterMode_);
}

void FlowField::processGesture(const GestureEvent& event) {
    if (event.gesture == WandGesture::ThrustIn)  {
        //emitterMode_ =  (emitterMode_ == 2) ? 0 : ++emitterMode_;  
        emitterMode_ =  (emitterMode_ + 1) % 3;  
        fx_.setEmitterMode(emitterMode_);
    }
}

void FlowField::update() {
    fl::Fx::DrawContext ctx(millis(), leds);
    fx_.draw(ctx);
}