

// Columns of bouncing balls

#include "BouncingBalls.h"

void BouncingBalls::begin() {
    const uint32_t now = millis();
    lastUpdateMs_ = now;
    lastPhysicsMs_ = now;
    initBalls();
}

void BouncingBalls::initBalls() {
    uint8_t x = 0;
    for (Ball& ball : balls_) {
        spawnBall(ball);
        ball.x = x * 5 + 5;
        ball.y = ball.y - random(0,15);
        x++;
    }
}

void BouncingBalls::spawnBall(Ball& ball) {

    // Have the balls start from above the screen.  Lets them move/bounce 
    // faster/higher initially so more of the upper screen is active
    ball.y = HEIGHT * 1.5 - 2;
    ball.velocity = 0.0f;
    ball.damping = random(80, 90) / 100.0f;
    ball.color = CHSV(random8(), 255, 255);
}

void BouncingBalls::updateBall(Ball& ball, float dt) {
    ball.y += ball.velocity * dt - 0.5f * GRAVITY * dt * dt;
    ball.velocity -= GRAVITY * dt;

    if (ball.y <= 0.0f && ball.velocity < 0.0f) {
        ball.y = 0.0f;
        ball.velocity = -ball.velocity * ball.damping;

        const float bounceHeight =
            ball.velocity * ball.velocity / (2.0f * GRAVITY);

        if (bounceHeight < MIN_BOUNCE_HEIGHT) {
            spawnBall(ball);
        }
    }
}

void BouncingBalls::drawBall(const Ball& ball) {
    const int x = ball.x;
    const int y = static_cast<int>(ball.y);
    const float fraction = ball.y - y;

    const uint8_t upperScale =
        static_cast<uint8_t>(fraction * 255.0f);

    const uint8_t lowerScale = 255 - upperScale;

    CRGB lowerColor = ball.color;
    CRGB upperColor = ball.color;

    lowerColor.nscale8(lowerScale);
    upperColor.nscale8(upperScale);

    for (int dx = 0; dx < 3; ++dx) {
        setPixel(x-1 + dx, y,     lowerColor);
        setPixel(x-1 + dx, y + 1, ball.color);
        setPixel(x-1 + dx, y + 2, upperColor);
    }
}

void BouncingBalls::update() {

    const uint32_t now = millis();

    // Additional protection on millis underflow.  Never allow an animation to lock
    // out the processor having to catch up on an arbitrarily large backlog.
    constexpr int MAX_CATCHUP_STEPS = 5;
    int steps = 0;

    while(now - lastPhysicsMs_ >= PHYSICS_PERIOD_MS && steps < MAX_CATCHUP_STEPS) {
        lastPhysicsMs_ += PHYSICS_PERIOD_MS;

        // Use range-based for loop (like foreach)
        for (Ball& ball : balls_) {
            updateBall(ball , PHYSICS_PERIOD_MS / 1000.0f);
        }
    } 
    if (now - lastPhysicsMs_ >= PHYSICS_PERIOD_MS) {
        lastPhysicsMs_ = now;
    }

    if (now - lastUpdateMs_ < UPDATE_PERIOD_MS)
        return;

    lastUpdateMs_ += UPDATE_PERIOD_MS; 

    fill_solid(leds, NUM_LEDS, CRGB::Black);
    for (const Ball& ball : balls_) {
        drawBall(ball);
    }
}
