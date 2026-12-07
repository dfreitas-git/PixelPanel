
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
    const char* name() const override { return "HIKE"; }
    void begin() override;
    void onSingleClick() override;
    void processPose(const WandPacket& packet) override;
    void render(PixelFramebuffer& fb) override;
    int preferredDiffuserPosition() const override { return 0; }

private:
    enum class Action {
        Idle,
        Walking,
        Startled,
        Running,
        Swatting
    };

    enum class SceneState {
        Walking,
        DisturbingNest,
        BeesEmerging,
        UnderAttack,
        Fleeing,
        Escaped
    };
    
    SceneState state_ = SceneState::Walking;
    uint32_t stateStartMs_ = 0;

    static constexpr uint32_t PHYSICS_PERIOD_MS = 20;
    uint32_t lastPhysicsMs_ = 0;

    static constexpr uint32_t RENDER_PERIOD_MS = 20;
    uint32_t lastRenderMs_ = 0;

    struct Character {
        float x = 0.0f;
        float y = 0.0f;
        float vx = 0.0f;
        float vy = 0.0f;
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
    Background background_[10];

    struct Bee {
        float x = 0.0f;
        float y = 0.0f;
        float vx = 0.0f;
        float vy = 0.0f;
        bool active = false;
        RGB color = {255,150,0};  //yellow
        uint8_t targetCharacter = 0;;
        uint32_t lastDirectionChangeMs = 0;
    };

    // Bee "particles"
    static constexpr int MAX_BEES = 40;
    Bee bees_[MAX_BEES];
    int beeCount_ = 0;
    uint32_t beesEmergingMs_ = 0;
    static constexpr uint32_t BEE_SPAWN_RATE_MS = 25;

    // For the background objects (everything placed in world coords)
    // The "camera" is the 30x30 PixelPanel view into the world.
    // cameraX_ is the right most origin of the view window.
    static constexpr int WORLD_WIDTH = 300;
    float cameraX_ = WORLD_WIDTH - COLUMNS;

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

    palette c_;
    GraphicsPrimitives& graphics_;
    uint16_t charMovePeriod_ = 50;
    uint32_t lastCharUpdateMs_ = 0;
    float nestTriggerX_ = 0.0f;

    int worldToScreenX(float worldX) const {
        return static_cast<int>(roundf(cameraX_ - worldX));
    }

    void resetScene() ;
    void initCharacters();
    void initBackground();
    void updateAnimation();
    void updateWalking(uint32_t now);
    void updateDisturbingNest(uint32_t now);
    void updateBeesEmerging(uint32_t now);
    void updateUnderAttack(uint32_t now);
    void updateFleeing(uint32_t now);
    void updateEscaped(uint32_t now);
    void updateCharacterAnimations(uint32_t now);
    void clearBees();
    bool addBee(float x, float y, RGB color);
    void aimBee(Bee& bee, float targetX, float targetY, float speed);
    void updateBees(float dt);
    void renderBees(PixelFramebuffer& fb);
    void drawCentered(PixelFramebuffer& fb, const char* text, int y, RGB color);
    void updateCamera();
    void setState(SceneState newState);
    void setAnimation( Character& ch, const CharacterSprites::Animation& animation);

};
