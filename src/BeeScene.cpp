
#include "BeeScene.h"
#include "CharacterSprites.h"

void BeeScene::begin() { 
     resetScene();
}

void BeeScene::onSingleClick() { 
}

void BeeScene::processPose(const WandPacket& packet) {
}

void BeeScene::setAnimation( Character& ch, const CharacterSprites::Animation& animation) {
    ch.animation = &animation;
    ch.frameIndex = 0;
    ch.lastFrameMs = millis();
}

void BeeScene::setState(SceneState newState) {
    state_ = newState;
    stateStartMs_ = millis();
}

void BeeScene::updateAnimation() {
    uint32_t now = millis();

    switch (state_) {
        case SceneState::Walking:
            updateWalking(now);
            break;

        case SceneState::DisturbingNest:
            updateDisturbingNest(now);
            break;

        case SceneState::BeesEmerging:
            updateBeesEmerging(now);
            break;

        case SceneState::UnderAttack:
            updateUnderAttack(now);
            break;

        case SceneState::Fleeing:
            updateFleeing(now);
            break;

        case SceneState::Escaped:
            updateEscaped(now);

            // If the scene was reset during updateEscaped, then we shouldn't continue
            // This was causing long stalls at the end of the animation because millis()
            // Was set above upon entering updateAnimation, and when the Escaped state 
            // timed out at 5-seconds and called resetScene().  That could cause the
            // "now - lastPhysicsMs_" calculation below to underflow and the while loop
            // would cycle through 200+ million cycles to catch up...
            if (state_ == SceneState::Walking)
                return;  
            break;
    }

    // Additional protection on millis underflow.  Never allow an animation to lock
    // out the processor having to catch up on an arbitrarily large backlog.
    constexpr int MAX_CATCHUP_STEPS = 5;
    int steps = 0;

    while(now - lastPhysicsMs_ >= PHYSICS_PERIOD_MS && steps < MAX_CATCHUP_STEPS) {
        lastPhysicsMs_ += PHYSICS_PERIOD_MS;
        updateBees(PHYSICS_PERIOD_MS / 1000.0f);
        ++steps;
    }
    if (now - lastPhysicsMs_ >= PHYSICS_PERIOD_MS) {
        lastPhysicsMs_ = now;
    }

    updateCharacterAnimations(now);
    updateCamera();
}

void BeeScene::updateCharacterAnimations(uint32_t now) {
}

void BeeScene::updateBees(float dt) {
    for(int i=0; i < beeCount_; i++) {

        // Change bee direction slowly so they look more natural
        Bee* b = &bees_[i];

        b->x += b->vx * dt;
        b->y += b->vy * dt;

        // Throw some random position changes into the bee path 
        uint32_t now = millis();
        if (now - b->lastDirectionChangeMs >= 25) {
            b->x += random(-10, 10) / 10.0f;
            b->y += random(-10, 10) / 10.0f;
            b->lastDirectionChangeMs = now;
        }

        // if the bee wandered too far away from the character, vector it back 
        const Character& ch = characters_[b->targetCharacter];

        const float centerX = ch.x - CharacterSprites::WIDTH / 2;
        const float centerY = ch.y + CharacterSprites::HEIGHT / 2 + 4;

        const float dx = centerX - b->x;
        const float dy = centerY - b->y;
        
        constexpr float SWARM_RADIUS = 7.0f;
        
        if (dx * dx + dy * dy > SWARM_RADIUS * SWARM_RADIUS) {
            aimBee(*b, centerX, centerY, 35.0f);
        }
    }
}

void BeeScene::updateCamera() {
    cameraX_ = characters_[0].x + 5.0f;
    cameraX_ = constrain(cameraX_, float(COLUMNS - 1), float(WORLD_WIDTH - 1));
}

void BeeScene::updateWalking(uint32_t now) {

    // Update the two walking stick figures
    for(int i =0; i<2; i++) {
        Character* ch = &characters_[i];
    
        if (now - ch->lastFrameMs >= ch->animation->framePeriodMs) {
            ch->lastFrameMs = now;

            ch->x++;
    
            if (characters_[0].x >= nestTriggerX_+5) {
                setState(SceneState::DisturbingNest);
            } else if (ch->frameIndex + 1 < ch->animation->frameCount) {
                ch->frameIndex++;
            } else if (ch->animation->loop) {
                ch->frameIndex = 0;
            }
        }
    }
}

void BeeScene::updateDisturbingNest(uint32_t now) {

    for(int i =0; i<2; i++) {
        Character* ch = &characters_[i];
        setAnimation(*ch, CharacterSprites::standAnimation);
        ch->frameIndex=0;
    }
    setState(SceneState::BeesEmerging);
    beesEmergingMs_ = now;
}

void BeeScene::updateBeesEmerging(uint32_t now) {

    if (beeCount_ < MAX_BEES && now - beesEmergingMs_ >= BEE_SPAWN_RATE_MS) {
        beesEmergingMs_ = now;

        const Background& bg = background_[9];
        addBee(bg.x - BackgroundSprites::WIDTH / 2, bg.y + 3, c_.yellow);
    }

    if (now - stateStartMs_ >= 1500) {
        setState(SceneState::UnderAttack);
        setAnimation(characters_[0], CharacterSprites::jumpAnimation);
        characters_[0].frameIndex=0;
        setAnimation(characters_[1], CharacterSprites::swatAnimation);
        characters_[1].frameIndex=0;
    }
}

void BeeScene::updateUnderAttack(uint32_t now) {
    for(int i =0; i<2; i++) {
        Character* ch = &characters_[i];
    
        if (now - ch->lastFrameMs >= ch->animation->framePeriodMs) {
            ch->lastFrameMs = now;
            if (ch->frameIndex + 1 < ch->animation->frameCount) {
                ch->frameIndex++;
            } else if (ch->animation->loop) {
                ch->frameIndex = 0;
            }
        }
    }
    if (now - stateStartMs_ >= 2000) {
        setState(SceneState::Fleeing);
        for(int i =0; i<2; i++) {
            Character& ch = characters_[i];
            setAnimation(ch, CharacterSprites::runAnimation);
            ch.frameIndex=0;
        }
    }
}

void BeeScene::updateFleeing(uint32_t now) {

    // Update the two walking stick figures
    for(int i =0; i<2; i++) {
        Character* ch = &characters_[i];
    
        if (now - ch->lastFrameMs >= ch->animation->framePeriodMs) {
            ch->lastFrameMs = now;
            ch->x++;
            if (characters_[0].x >= 210.0) {
               setState(SceneState::Escaped); 
               clearBees();
            } else if (ch->frameIndex + 1 < ch->animation->frameCount) {
                ch->frameIndex++;
            } else if (ch->animation->loop) {
                ch->frameIndex = 0;
            }
        }
    }
}

void BeeScene::updateEscaped(uint32_t now) {
    if (now - stateStartMs_ >= scrollDurationMs_ + 1000) {
        resetScene();
    } else {
        setAnimation(characters_[0], CharacterSprites::escapedAnimationA);
        characters_[0].frameIndex=0;
        setAnimation(characters_[1], CharacterSprites::escapedAnimationB);
        characters_[1].frameIndex=0;
    }
}

void BeeScene::clearBees() {
    beeCount_=0;
}

void BeeScene::aimBee(Bee& bee, float targetX, float targetY, float speed) {
    float dx = targetX - bee.x;
    float dy = targetY - bee.y;
    float distance = sqrtf(dx * dx + dy * dy);

    if (distance > 0.001f) {
        bee.vx = speed * dx / distance;
        bee.vy = speed * dy / distance;
    }
}

bool BeeScene::addBee(float x, float y, RGB color) {
    if (beeCount_ >= MAX_BEES)
        return false;
    
    Bee& b = bees_[beeCount_];
   
    b.x = x;
    b.y = y;
    b.vx = 0.0f;
    b.vy = float(random(10,20));
    b.color = color;
    b.targetCharacter = beeCount_%5 ? 1 : 0;   // Most of the bees to char-1
    b.lastDirectionChangeMs = millis();

    // Get the assigned characters location so we can aim the bee there
    const Character& ch = characters_[b.targetCharacter];
    aimBee(b,ch.x - CharacterSprites::WIDTH/2, ch.y + CharacterSprites::HEIGHT/2 + 4, 15); 
    beeCount_++;

    return true;
}

void BeeScene::renderBees(PixelFramebuffer& fb) {
    for(int i=0; i<beeCount_;i++) {
        graphics_.writePixel( fb.data(), worldToScreenX(bees_[i].x), roundf(bees_[i].y), bees_[i].color);
    }
}

void BeeScene::render(PixelFramebuffer& fb) {

    const uint32_t now = millis();

    if (now - lastRenderMs_ < RENDER_PERIOD_MS)
        return;

    lastRenderMs_ = now;

    fb.clear();
    updateAnimation();

    // Draw the ground
    graphics_.drawRect(fb.data(),0,0,COLUMNS-1,2,0,c_.mmDark);


    // Draw background objects.
    // Use range-based for loop (like foreach)
    for (const Background& bg : background_) {
        graphics_.drawSprite(fb.data(), worldToScreenX(bg.x), roundf(bg.y), *bg.bgSprite, bg.colors);
    }

    // Draw characters.
    // Use range-based for loop (like foreach) again here
    for (const Character& ch : characters_) {
        graphics_.drawSprite(fb.data(), worldToScreenX(ch.x), roundf(ch.y),
            *ch.animation->frames[ch.frameIndex], ch.colors
        );
    }

   renderBees(fb);

    if(state_ == SceneState::Escaped) {
        constexpr uint32_t SCROLL_PERIOD_MS = 60;
        const char* text = "WE SHOULDN'T HAVE GONE LEFT...";
        int x = COLUMNS - static_cast<int>((millis() - stateStartMs_) / SCROLL_PERIOD_MS);
        graphics_.drawString( fb.data(), text, x, 22, c_.yellow, {0, 0, 0}); 
        scrollDurationMs_ = (COLUMNS + strlen(text) * 6) * SCROLL_PERIOD_MS;
    }
}

void BeeScene::drawCentered(PixelFramebuffer& fb, const char* text, int y, RGB color) {
    // Existing font occupies 6 columns per character.
    int len = 0;
    while (text[len] != '\0') ++len;
    graphics_.drawString(fb.data(), text, (PANEL_WIDTH - 6 * len) / 2, y, color, {0, 0, 0});
}

void BeeScene::resetScene() {
    setState(SceneState::Walking);
    nestTriggerX_ = 113.0f;
    initBackground();
    initCharacters();
    cameraX_ = COLUMNS-1;
    clearBees();
    uint32_t now = millis();
    lastPhysicsMs_ = now;
    lastRenderMs_ = now;
}

void BeeScene::initCharacters() {
    Character* ch = &characters_[0];
    ch->x = 0.0f;
    ch->y = 0.0f;
    ch->colors[0] = c_.white;
    ch->colors[1] = c_.green32;
    ch->colors[2] = c_.green;
    ch->colors[3] = c_.olivegreen;
    ch->colors[4] = c_.red32;
    ch->animation = &CharacterSprites::walkAnimation;
    ch->frameIndex = 3;
    ch->lastFrameMs = millis();

    ch = &characters_[1];
    ch->x = -10.0f;
    ch->y = 0.0f;
    ch->colors[0] = c_.white;
    ch->colors[1] = c_.pixelscoreblue;
    ch->colors[2] = c_.pixelgameblue;
    ch->colors[3] = c_.blue;
    ch->colors[4] = c_.red32;
    ch->animation = &CharacterSprites::walkAnimation;
    ch->frameIndex = 0;
    ch->lastFrameMs = millis();
}

void BeeScene::initBackground() {
    Background* bg = &background_[0];
    bg->x = 20.0f;
    bg->y = 0.0f;
    bg->bgSprite = &BackgroundSprites::rock1;
    bg->colors[0] = c_.gray16;

    bg = &background_[1];
    bg->x = 30.0f;
    bg->y = 0.0f;
    bg->bgSprite = &BackgroundSprites::rock2;
    bg->colors[0] = c_.gray16;

    bg = &background_[2];
    bg->x = 40.0f;
    bg->y = 0.0f;
    bg->bgSprite = &BackgroundSprites::tree;
    bg->colors[0] = c_.mmCharred;
    bg->colors[1] = c_.green32;
    bg->colors[2] = c_.green16;

    bg = &background_[3];
    bg->x = 50.0f;
    bg->y = 0.0f;
    bg->bgSprite = &BackgroundSprites::rock2;
    bg->colors[0] = c_.gray16;

    bg = &background_[4];
    bg->x = 60.0f;
    bg->y = 0.0f;
    bg->bgSprite = &BackgroundSprites::rock1;
    bg->colors[0] = c_.gray16;

    bg = &background_[5];
    bg->x = 70.0f;
    bg->y = 0.0f;
    bg->bgSprite = &BackgroundSprites::rock2;
    bg->colors[0] = c_.gray16;

    bg = &background_[6];
    bg->x = 80.0f;
    bg->y = 0.0f;
    bg->bgSprite = &BackgroundSprites::tree;
    bg->colors[0] = c_.mmCharred;
    bg->colors[1] = c_.green32;
    bg->colors[2] = c_.green16;

    bg = &background_[7];
    bg->x = 89.0f;
    bg->y = 0.0f;
    bg->bgSprite = &BackgroundSprites::rock1;
    bg->colors[0] = c_.gray16;

    bg = &background_[8];
    bg->x = 96.0f;
    bg->y = 0.0f;
    bg->bgSprite = &BackgroundSprites::rock2;
    bg->colors[0] = c_.gray16;

    bg = &background_[9];
    bg->x = nestTriggerX_;
    bg->y = 0.0f;
    bg->bgSprite = &BackgroundSprites::beehive;
    bg->colors[0] = c_.salmon;

}
