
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
        float x = 0.0f;
        float y = 0.0f;
        const CharacterSprites::Animation* animation = nullptr;
        uint8_t frameIndex = 0;
        uint32_t lastFrameMs = 0;
        RGB colors[10] = {};
    };
    Character characters_[2];
    
    struct Background {
        float x = 0.0f;
        float y = 0.0f;
        const BackgroundSprites::Sprite* bgSprite = nullptr;
        RGB colors[10] = {};
    };
    Background background_[9];

    struct Bee {
        bool active;
        float x;
        float y;
        float vx;
        float vy;
        uint8_t targetCharacter;
    };

    // For the background objects (everything placed in world coords)
    // The "camera" is the 30x30 PixelPanel view into the world.
    // cameraX_ is the right most origin of the view window.
    static constexpr int WORLD_WIDTH = 120;
    float cameraX_ = WORLD_WIDTH - COLUMNS;

    int worldToScreenX(float worldX) const {
        return static_cast<int>(roundf(cameraX_ - worldX));
    }

    enum class SceneryType {
        Tree,
        Rock,
        Bush,
        BeeNest,
    };

    struct SceneryObject {
        int worldX;
        int worldY;
        SceneryType type;
    };

    static constexpr SceneryObject scenery[] = {
        {  20, 3, SceneryType::Tree },
        {  42, 3, SceneryType::Rock }
    };


    void resetScene() ;
    void initCharacters();
    void initBackground();

    palette c_;
    GraphicsPrimitives& graphics_;
    uint16_t charMovePeriod_ = 50;
    uint32_t lastCharUpdateMs_ = 0;

};
