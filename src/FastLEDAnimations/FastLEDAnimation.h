#pragma once
#include <Arduino.h>
#include <FastLED.h>
#include <Scene.h>
#include <graphicsAnimations.h>

class FastLEDAnimation {
public:
    static constexpr int WIDTH = COLUMNS;
    static constexpr int HEIGHT = ROWS;
    static constexpr int NUM_LEDS = WIDTH * HEIGHT;
    static uint16_t XY(uint8_t x, uint8_t y) { return y * WIDTH + x; }
    virtual ~FastLEDAnimation() = default;
    virtual void begin() {}
    virtual void update() = 0;
    virtual void processGesture(const GestureEvent& event) {}
    virtual int preferredDiffuserPosition() const { return 50; }
protected:
    // Array reference preserves sizeof(leds) and array-based FastLED APIs.
    explicit FastLEDAnimation(CRGB (&buffer)[NUM_LEDS]) : leds(buffer) {}
    CRGB (&leds)[NUM_LEDS];

    void setPixel(int x, int y, const CRGB& color) {
        if (x < 0 || x >= WIDTH || y < 0 || y >= HEIGHT)
            return;

        leds[XY(x, y)] = color;
    }
};
