#include "FastLEDScene.h"

// Preserve the existing PanelController construction interface.
FastLEDScene::FastLEDScene(GraphicsAnimations& animations) {
    (void)animations;
}

void FastLEDScene::startActiveAnimation() {
    fill_solid(leds, NUM_LEDS, CRGB::Black);
    animations_[activeIndex_]->begin();
}

void FastLEDScene::begin() {
    activeIndex_ = 0;
    startActiveAnimation();
}

void FastLEDScene::onSingleClick() {
    activeIndex_ = (activeIndex_ + 1) % NUM_ANIMATIONS;
    startActiveAnimation();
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

void FastLEDScene::render(PixelFramebuffer& framebuffer) {
    updateAnimation();
    copyToFramebuffer(framebuffer);
}
