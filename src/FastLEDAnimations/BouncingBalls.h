
#pragma once

#include "FastLEDAnimation.h"

class BouncingBalls : public FastLEDAnimation {

public:
    explicit BouncingBalls(CRGB (&buffer)[NUM_LEDS]) : FastLEDAnimation(buffer) {}

    void begin() override;
    void update() override;

    int preferredDiffuserPosition() const override {
        return 30;
    }

private:

    static constexpr uint32_t UPDATE_PERIOD_MS = 16;
    static constexpr uint32_t PHYSICS_PERIOD_MS = 10;
    uint32_t lastUpdateMs_ = 0;
    uint32_t lastPhysicsMs_ = 0;

    struct Ball {
        uint8_t x;
        float y;
        float velocity;
        float damping;
        CRGB color;
    };

    static constexpr uint8_t NUM_BALLS = 5;
    static constexpr float GRAVITY = 50.0f;
    static constexpr float MIN_BOUNCE_HEIGHT = 2.0f;
    
    Ball balls_[NUM_BALLS];

    void initBalls();
    void spawnBall(Ball& ball);
    void updateBall(Ball& ball, float dt);
    void drawBall(const Ball& ball);

};