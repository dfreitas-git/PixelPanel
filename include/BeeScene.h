
#pragma once
#include <Arduino.h>
#include "Scene.h"
#include "SpriteTypes.h"
#include "graphicsPrimitives.h"

/* Class that implements a simple Archimedean Sprial drawing.
   The speed of drawing will be controlled with roll, the shape will be 
   controlled with pitch.  There is a "onSingleClick()" mode switch that 
   will draw the advancing color always in one contunious direction or 
   have it bounce back and forth (reverse mode).
 */

class BeeScene : public Scene {
public:
    explicit BeeScene(GraphicsPrimitives& graphics) : graphics_(graphics) {}
    const char* name() const override { return "BEES"; }
    void begin() override;
    void onSingleClick() override;
    void processPose(const WandPacket& packet) override;
    void render(PixelFramebuffer& fb) override;
    int preferredDiffuserPosition() const override { return 0; }
    void updateAnimation();

private:
    enum class Action {
        Idle,
        Walking,
        Startled,
        Running,
        Swatting
    };
    
    struct Character {
        float x;
        float y;
        const CharacterSprites::Animation* animation;
        uint8_t frameIndex;
        uint32_t lastFrameMs;
        RGB colors[10] = {};
    };

    Character characters_[2];

    struct Bee {
        bool active;
        float x;
        float y;
        float vx;
        float vy;
        uint8_t targetCharacter;
    };

    void initCharacters();

    palette c_;
    GraphicsPrimitives& graphics_;
    uint16_t charMovePeriod_ = 50;
    uint32_t lastCharUpdateMs_ = 0;

    template<size_t H, size_t W, size_t N>
    void drawSprite(PixelFramebuffer& fb, int x, int y, const char (&sprite)[H][W], const RGB (&colors)[N]);

};
