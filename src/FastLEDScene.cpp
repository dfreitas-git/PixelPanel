#include "FastLEDScene.h"

// Preserve the existing PanelController construction interface.
FastLEDScene::FastLEDScene(GraphicsAnimations& animations) {
    (void)animations;
}

void FastLEDScene::startActiveAnimation() {
    fill_solid(leds, NUM_LEDS, CRGB::Black);
    animations_[activeIndex_]->begin();
    animationStartMs_ = millis();
}

void FastLEDScene::begin() {
    activeIndex_ = 0;
    startActiveAnimation();
}

void FastLEDScene::setAutoRotate(bool mode) {
    autoRotate_ = mode;
}

void FastLEDScene::onSingleClick() {
    advanceAnimation();
}

void FastLEDScene::processPose(const WandPacket& packet) {
    (void)packet;
}

void FastLEDScene::processGesture(const GestureEvent& event) {
    animations_[activeIndex_]->processGesture(event);
}

void FastLEDScene::updateAnimation() {
    animations_[activeIndex_]->update();
}

int FastLEDScene::preferredDiffuserPosition() const {
    return animations_[activeIndex_]->preferredDiffuserPosition();
}

void FastLEDScene::copyToFramebuffer(PixelFramebuffer& fb) {
    for (int y = 0; y < ROWS; ++y) {
        for (int x = 0; x < COLUMNS; ++x) {
            const CRGB& color = leds[FastLEDAnimation::XY(x, y)];
            fb.setPixel(x, y, color.r, color.g, color.b);
        }
    }
}

void FastLEDScene::advanceAnimation() {
    activeIndex_ = (activeIndex_ + 1) % NUM_ANIMATIONS;
    startActiveAnimation();
}

void FastLEDScene::render(PixelFramebuffer& framebuffer) {
    const uint32_t now = millis();

    if (autoRotate_ && now - animationStartMs_ >= AUTO_ROTATE_PERIOD_MS) {
        advanceAnimation();
    }
    updateAnimation();
    copyToFramebuffer(framebuffer);
}