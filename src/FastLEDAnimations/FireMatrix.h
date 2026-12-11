#pragma once
#include "FastLEDAnimation.h"

class FireMatrix : public FastLEDAnimation {
public:
    explicit FireMatrix(CRGB (&buffer)[NUM_LEDS]) : FastLEDAnimation(buffer) {}
    void begin() override;
    void update() override;
    int preferredDiffuserPosition() const override { return 10; }
private:
    // Original example's slider defaults; tune for the 30x30 panel here.
    static constexpr uint16_t SCALE_XY = 20;
    static constexpr float SPEED_Y = 1.0f;
    static constexpr uint16_t INV_SPEED_Z = 20;
    static constexpr uint8_t BRIGHTNESS = 255;
    static constexpr uint8_t PALETTE = 0; // 0=fire, 1=green, 2=blue
    uint32_t lastMs_ = 0;
    uint32_t yOffset_ = 0;
    float yFraction_ = 0;
    uint32_t elapsedMs_ = 0;
    CRGBPalette16 myPal_;
    uint8_t getPaletteIndex(uint32_t millis32, int i, int j, uint32_t y_speed);
};
