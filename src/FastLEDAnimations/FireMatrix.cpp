#include "FireMatrix.h"

// Adapted from the supplied FastLED FireMatrix example.
// Perlin noise fire procedure
// 16x16 rgb led matrix demo
// Yaroslaw Turbin, 22.06.2020
// https://vk.com/ldirko
// https://www.reddit.com/user/ldirko/
// https://www.reddit.com/r/FastLED/comments/hgu16i/my_fire_effect_implementation_based_on_perlin/
// Based on the code found at: https://editor.soulmatelights.com/gallery/1229-

// HOW THE FIRE EFFECT WORKS:
// 1. We use Perlin noise with time offset for X and Z coordinates
//    to create a naturally scrolling fire pattern that changes over time
// 2. We distort the fire noise to make it look more realistic
// 3. We subtract a value based on Y coordinate to shift the fire color in the palette
//    (not just brightness). This creates a fade-out effect from the bottom of the matrix to the top
// 4. The palette is carefully designed to give realistic fire colors


DEFINE_GRADIENT_PALETTE(firepal){
    // Traditional fire palette - transitions from white to yellow to red
    0,   0,   0,   0,  // black (space above fire)
    32,  255, 0,   0,  // red (tips of flames)
    190, 255, 255, 0,  // yellow (middle of flames)
    255, 255, 255, 255 // white (hottest part/base of flames)
};

DEFINE_GRADIENT_PALETTE(electricGreenFirePal){
    // Green fire palette - for a toxic/alien look
    0,   0,   0,   0,  // black (space above fire)
    32,  0,   70,  0,  // dark green (tips of flames)
    190, 57,  255, 20, // electric neon green (middle of flames)
    255, 255, 255, 255 // white (hottest part/base of flames)
};

DEFINE_GRADIENT_PALETTE(electricBlueFirePal) {
    // Blue fire palette - for a cold/ice fire look
    0,   0,   0,   0,    // Black (space above fire)
    32,  0,   0,  70,    // Dark blue (tips of flames)
    128, 20, 57, 255,    // Electric blue (middle of flames)
    255, 255, 255, 255   // White (hottest part/base of flames)
};


void FireMatrix::begin() {
    lastMs_ = millis();
    elapsedMs_ = 0;
    yOffset_ = 0;
    yFraction_ = 0;
    switch (PALETTE) {
        case 1: myPal_ = electricGreenFirePal; break;
        case 2: myPal_ = electricBlueFirePal; break;
        default: myPal_ = firepal; break;
    }
}

uint8_t FireMatrix::getPaletteIndex(uint32_t millis32, int i, int j, uint32_t y_speed) {
    const uint32_t x = i * SCALE_XY;
    const uint32_t y = j * SCALE_XY + y_speed;
    const uint32_t z = static_cast<uint16_t>(millis32 / INV_SPEED_Z);
    const uint16_t noise16 = inoise16(x << 8, y << 8, z << 8);
    const uint8_t noise_val = noise16 >> 8;

    // j=HEIGHT-1 is the base of the fire. Use unsigned 0..255.
    const uint8_t subtraction_factor = (HEIGHT - 1 - j) * 255 / (HEIGHT - 1);
    return qsub8(noise_val, subtraction_factor);
}

void FireMatrix::update() {
    // Replace TimeWarp with elapsed-time accumulation, retaining fractional speed.
    const uint32_t now = millis();
    const uint32_t dt = now - lastMs_;
    lastMs_ = now;
    elapsedMs_ += dt;
    const float advance = dt * SPEED_Y + yFraction_;
    const uint32_t whole = static_cast<uint32_t>(advance);
    yOffset_ += whole;
    yFraction_ = advance - whole;

    for (int j = 0; j < HEIGHT; ++j) {
        for (int i = 0; i < WIDTH; ++i) {
            const uint8_t palette_index = getPaletteIndex(elapsedMs_, i, j, yOffset_);
            const CRGB c = ColorFromPalette(myPal_, palette_index, BRIGHTNESS);

            // PixelPanel uses bottom-left origin; hottest row maps to y=0.
            leds[XY(WIDTH - 1 - i, HEIGHT - 1 - j)] = c;
        }
    }
}
