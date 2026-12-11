#include "FastLEDNoise.h"

void FastLEDNoise::update() {
    // SPATIAL_SCALE:       Smaller, more detailed color formations
    // Z advancement rate:  Faster evolution of the formations
    uint32_t now = millis();
    constexpr uint16_t SPATIAL_SCALE = 40;
    const uint16_t z = static_cast<uint16_t>(now / 10);

    for (int y = 0; y < ROWS; ++y) {
        for (int x = 0; x < COLUMNS; ++x) {

            uint8_t noise = inoise8(
                x * SPATIAL_SCALE,
                y * SPATIAL_SCALE,
                z
            );

            CRGB color = CHSV(noise, 255, 200);
            leds[XY(x, y)] = color;
        }
    }
}

