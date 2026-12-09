
#include "FastLEDScene.h"

FastLEDScene::FastLEDScene( GraphicsAnimations& animations) : gAnim(animations) { }

int FastLEDScene::preferredDiffuserPosition() const {
    switch (activeEffect_) {
        case Effect::Noise:
            return 70;

        case Effect::FireMatrix:
            return 30;

        case Effect::Rainbow:
            return 20;

        default:
            return 10;
    }
}

void FastLEDScene::begin() { 
}

void FastLEDScene::onSingleClick() { 
}

void FastLEDScene::processPose(const WandPacket& packet) {
}

void FastLEDScene::updateAnimation() {
}

void FastLEDScene::copyToFramebuffer(PixelFramebuffer& fb) {
    for (int y = 0; y < ROWS; ++y) {
        for (int x = 0; x < COLUMNS; ++x) {
            const CRGB& color = leds[XY(x, y)];
            fb.setPixel(x, y, color.r, color.g, color.b);
        }
    }
}

void FastLEDScene::renderNoise() {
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

            CRGB color = CHSV(noise, 255, 150);
            leds[XY(x, y)] = color;
        }
    }
}

void FastLEDScene::renderFireMatrix() {
}

void FastLEDScene::renderRainbow() {
}

void FastLEDScene::render(PixelFramebuffer& framebuffer) {
    switch (activeEffect_) {
        case Effect::Noise:
            renderNoise();
            break;

        case Effect::FireMatrix:
            renderFireMatrix();
            break;

        case Effect::Rainbow:
            renderRainbow();
            break;
    }

    copyToFramebuffer(framebuffer);
}
