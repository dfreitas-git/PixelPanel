#pragma once
#include <Arduino.h>
#include "Scene.h"
#include "graphicsAnimations.h"
#include "FastLEDAnimations/FastLEDNoise.h"
#include "FastLEDAnimations/FireMatrix.h"
#include "FastLEDAnimations/FlowField.h"
#include "FastLEDAnimations/Wave2d.h"
#include "FastLEDAnimations/FadingDots.h"
#include "FastLEDAnimations/BouncingBalls.h"

class FastLEDScene : public Scene {
public:
    explicit FastLEDScene(GraphicsAnimations& animations);
    const char* name() const override { return "F.LED"; }
    void begin() override;
    void onSingleClick() override;
    void processPose(const WandPacket& packet) override;
    void processGesture(const GestureEvent& event) override;
    void render(PixelFramebuffer& fb) override;
    int preferredDiffuserPosition() const override;
    void updateAnimation();

    FastLEDScene(const FastLEDScene&) = delete;
    FastLEDScene& operator=(const FastLEDScene&) = delete;
    void setAutoRotate(bool mode);

private:
    static constexpr int NUM_LEDS = FastLEDAnimation::NUM_LEDS;

    // Construct the shared framebuffer before the animation objects.
    CRGB leds[NUM_LEDS];

    BouncingBalls bouncingBalls_{leds};
    FadingDots fadingDots_{leds};
    FastLEDNoise noise_{leds};
    FireMatrix fireMatrix_{leds};
    FlowField flowField_{leds};
    Wave2d wave2d_{leds};

    FastLEDAnimation* const animations_[6] = { 
        &bouncingBalls_,
        &fadingDots_, 
        &noise_, 
        &flowField_,
        &wave2d_,
        &fireMatrix_
    };

    static constexpr int NUM_ANIMATIONS = sizeof(animations_) / sizeof(animations_[0]);
    int activeIndex_ = 0;
    void startActiveAnimation();
    void copyToFramebuffer(PixelFramebuffer& fb);

    static constexpr uint32_t AUTO_ROTATE_PERIOD_MS = 60000;
    bool autoRotate_ = false;
    uint32_t animationStartMs_ = 0;

    void advanceAnimation();
};

