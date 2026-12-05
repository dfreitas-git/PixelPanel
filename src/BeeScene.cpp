
#include "BeeScene.h"
#include "CharacterSprites.h"

void BeeScene::begin() { 
     BeeScene::resetScene();
}

void BeeScene::onSingleClick() { 
}

void BeeScene::processPose(const WandPacket& packet) {
}

void BeeScene::updateAnimation() {
    uint32_t now = millis();

    // Update the two walking stick figures
    for(int i =0; i<2; i++) {
        Character& ch = characters_[i];
    
        if (now - ch.lastFrameMs >= ch.animation->framePeriodMs) {
            ch.lastFrameMs = now;

            ch.x++;
    
            if (ch.frameIndex + 1 < ch.animation->frameCount) {
                ch.frameIndex++;
            } else if (ch.animation->loop) {
                ch.frameIndex = 0;
            }
        }
    }

    cameraX_ = characters_[0].x + 5.0f;
    cameraX_ = constrain(cameraX_, float(COLUMNS - 1), float(WORLD_WIDTH - 1));

    // Once both characters walk off the left side of the screen, start over
    if (characters_[0].x >= WORLD_WIDTH + CharacterSprites::WIDTH && characters_[1].x >= WORLD_WIDTH + CharacterSprites::WIDTH) {
        resetScene();
    }
}

void BeeScene::render(PixelFramebuffer& fb) {
    fb.clear();
    updateAnimation();

    // Draw the ground
    graphics_.drawRect(fb.data(),0,0,COLUMNS-1,2,0,c_.mmDark);


    // Draw background objects.
    // Use range-based for loop (like foreach)
    for (const Background& bg : background_) {
        graphics_.drawSprite( fb.data(), worldToScreenX(bg.x), roundf(bg.y), *bg.bgSprite, bg.colors);
    }

    // Draw characters.
    // Use range-based for loop (like foreach) again here
    for (const Character& ch : characters_) {
        graphics_.drawSprite( fb.data(), worldToScreenX(ch.x), roundf(ch.y),
            *ch.animation->frames[ch.frameIndex], ch.colors
        );
    }
}

void BeeScene::resetScene() {
    initBackground();
    initCharacters();
    cameraX_ = COLUMNS-1;
}

void BeeScene::initCharacters() {
    Character* ch = &characters_[0];
    ch->x = 0.0f;
    ch->y = 0.0f;
    ch->colors[0] = c_.white;
    ch->colors[1] = c_.green32;
    ch->colors[2] = c_.green;
    ch->colors[3] = c_.green32;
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

}
