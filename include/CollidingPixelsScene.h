#pragma once
#include <Arduino.h>
#include "Scene.h"
#include "graphicsPrimitives.h"

/* class that implements the CollidingPixel game on the PixelPanel
   The game is simple, watch two pixels travel around the PixelPanel.  When
   the pixel paths intersect, thrust the wand forward.  The closer they are 
   together at the thrust moment, the higher the score.  If they are too far
   apart, you score zero and the game is over.  You get only one chance at 
   the first intersection point.  If you succeed, you move on to the next (harder)
   level.  Final total score is displayed at the end.
   
   You do have a chance to replay a level if you miss.  Within RETRY_MS, pressing
   the wand button will restart that level.   Single press on the button any other time 
   will restart the game from the beginning.
 */

class CollidingPixelsScene : public Scene {
public:
    explicit CollidingPixelsScene(GraphicsPrimitives& graphics) : graphics_(graphics) {}
    const char* name() const override { return "BUMPR"; }
    void begin() override;
    void onSingleClick() override;
    void processGesture(const GestureEvent& event) override;
    void render(PixelFramebuffer& framebuffer) override;
    int preferredDiffuserPosition() const override { return 0; }

private:
    enum class State { Ready, Playing, Result, Retry, GameOver };

    struct Trajectory {
        float x0, y0;
        float vx, vy;
        float amplitude;
        float cycles;
        uint32_t durationMs;
    };

    struct Pixel { 
        float x, y; 
        MyRGB color; 
    };

    struct Round { 
        Trajectory a, b; 
        uint32_t collisionTimeMs; 
    };

    Trajectory makeTrajectory(
        float startX, float startY,
        float targetX, float targetY,
        uint32_t durationMs);

    Trajectory makeReflectedTrajectory(
        float startX, float startY,
        float collisionX, float collisionY,
        int mirrorX, int mirrorY,
        uint32_t collisionTimeMs
    );

    Trajectory makeSineTrajectory(
        float startX, float startY,
        float targetX, float targetY,
        uint32_t collisionTimeMs,
        float amplitude,
        float cycles
    );

    void evaluateTrajectory(
        const Trajectory& trajectory,
        uint32_t elapsedMs,
        float& x,
        float& y
    );

    static constexpr uint32_t COUNTDOWN_MS = 3000;  // 3,2,1 count down before a level starts
    static constexpr uint32_t RESULT_MS = 1700;
    static constexpr uint32_t RETRY_MS = 7000;     // If user single clicks within this time after a miss, the level is restarted
    static constexpr uint32_t GRACE_MS = 180;
    static constexpr int FINAL_ROUND = 15;         // Last level implemented

    GraphicsPrimitives& graphics_;
    State state_ = State::Ready;
    uint32_t stateStartMs_ = 0;
    uint32_t thrustMs_ = 0;
    bool thrustPending_ = false;
    bool roundSucceeded_ = false;
    int roundNumber_ = 1;
    int roundScore_ = 0;
    int totalScore_ = 0;
    int bestScore_ = 0; // RAM only; retained while scene object exists
    Round round_ {};
    palette c_;
    Pixel a_ {0, 0, c_.salmon};
    Pixel b_ {0, 0, c_.pixelgameblue};

    void enter(State state, uint32_t now);
    void startNewGame();
    void setupRound();
    void positionAt(uint32_t elapsedMs);
    static float reflected(float position, float maximum);
    float distance() const;
    void finishRound(bool attempted);
    void drawCentered(PixelFramebuffer& fb, const char* text, int y, MyRGB color);
};
