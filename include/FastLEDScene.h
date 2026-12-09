
#pragma once

#include <Arduino.h>
#include "Scene.h"
#include "graphicsAnimations.h"
#include <FastLED.h>

/* 
   Class that interfaces with fastLED library to create interesting 2D displays.
*/


class FastLEDScene : public Scene {
public:
    explicit FastLEDScene(GraphicsAnimations& animations);
    const char* name() const override { return "F.LED"; }
    void begin() override;
    void onSingleClick() override;
    void processPose(const WandPacket& packet) override;
    void render(PixelFramebuffer& fb) override;
    int preferredDiffuserPosition() const override;
    void updateAnimation();

private:
    enum class Effect {
        Noise,
        Plasma,
        Rainbow,
        Count
    };
    
    Effect activeEffect_ = Effect::Noise;

    GraphicsAnimations& gAnim;
    static const int RENDER_PERIOD_MS = 20;
    uint32_t lastRenderMs_ = 0;

    static constexpr int NUM_LEDS = ROWS* COLUMNS;

    CRGB leds_[NUM_LEDS];

    static uint16_t XY(uint8_t x, uint8_t y) {
        return y * COLUMNS + x;
    }

    //void renderNoise(PixelFramebuffer& fb, uint32_t now);
    //void renderPlasma(PixelFramebuffer& fb, uint32_t now);
    //void renderRainbow(PixelFramebuffer& fb, uint32_t now);
    void renderNoise();
    void renderPlasma();
    void renderRainbow();

    void copyToFramebuffer(PixelFramebuffer& framebuffer);

};