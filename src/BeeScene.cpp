
#include "BeeScene.h"
#include "CharacterSprites.h"

void BeeScene::begin() { 
     BeeScene::initCharacters();
}

void BeeScene::onSingleClick() { 
}

void BeeScene::processPose(const WandPacket& packet) {
}

void BeeScene::updateAnimation() {
    uint32_t now = millis();

    for(int i =0; i<2; i++) {
        Character& ch = characters_[i];
    
        if (now - ch.lastFrameMs >= ch.animation->framePeriodMs) {
            ch.lastFrameMs = now;

            ch.x--;
    
            if (ch.x <= -CharacterSprites::WIDTH) {
                ch.x = COLUMNS - 1;
            }
    
            if (ch.frameIndex + 1 < ch.animation->frameCount) {
                ch.frameIndex++;
            } else if (ch.animation->loop) {
                ch.frameIndex = 0;
            }
        }
    }
}

template<size_t H, size_t W, size_t N>
void BeeScene::drawSprite(PixelFramebuffer& fb, int x, int y, 
                          const char (&sprite)[H][W], const RGB (&colors)[N]) {
    for (size_t row = 0; row < H; row++) {
        for (size_t col = 0; col < W - 1; col++) {

            // Decoding the ASCII digits 0-9 so just subtract the digit from "0" to get the offset
            int index = sprite[row][col] - '0';

            if (index >= 0 && index <= 9 &&
                index < static_cast<int>(N)) {

                graphics_.writePixel(
                    fb.data(),
                    x + static_cast<int>(col),
                    y + static_cast<int>(H - 1 - row),
                    colors[index]
                );
            }
        }
    }
}

    
void BeeScene::render(PixelFramebuffer& fb) {
    fb.clear();
    updateAnimation();
    drawSprite(fb, roundf(characters_[0].x), roundf(characters_[0].y),
        *characters_[0].animation->frames[characters_[0].frameIndex], characters_[0].colors);
    drawSprite(fb, roundf(characters_[1].x), roundf(characters_[1].y),
        *characters_[1].animation->frames[characters_[1].frameIndex], characters_[1].colors);
}

void BeeScene::initCharacters() {

    characters_[0].x = 20.0f;
    characters_[0].y = 0.0f;
    characters_[0].colors[0] = c_.white;
    characters_[0].colors[1] = c_.green32;
    characters_[0].colors[2] = c_.green;
    characters_[0].colors[3] = c_.green32;
    characters_[0].animation = &CharacterSprites::walkAnimation;
    characters_[0].frameIndex = 3;
    characters_[0].lastFrameMs = millis();

    characters_[1].x = 30.0f;
    characters_[1].y = 0.0f;
    characters_[1].colors[0] = c_.white;
    characters_[1].colors[1] = c_.pixelscoreblue;
    characters_[1].colors[2] = c_.pixelgameblue;
    characters_[1].colors[3] = c_.blue;
    characters_[1].animation = &CharacterSprites::walkAnimation;
    characters_[1].frameIndex = 0;
    characters_[1].lastFrameMs = millis();
}
