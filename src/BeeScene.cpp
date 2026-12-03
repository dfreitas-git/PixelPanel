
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

    Character& ch = characters_[0];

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

template<size_t H, size_t W>
void BeeScene::drawSprite(PixelFramebuffer& fb, int x, int y, const char (&sprite)[H][W], RGB color) {
    RGB fgColor;
    for (size_t row = 0; row < H; row++) {
        for (size_t col = 0; col < W - 1; col++) {
            bool writeColor = true;
            switch(sprite[row][col]) {
                case '#' :
                fgColor = color;
                break;

                case 'r' :
                fgColor = c_.red;
                break;

                case 'b' :
                fgColor = c_.blue;
                break;

                case 'p' :
                fgColor = c_.purple;
                break;

                case 'y' :
                fgColor = c_.yellow;
                break;

                default :
                writeColor = false;
            }

            if(writeColor) {
                graphics_.writePixel(fb.data(), x + static_cast<int>(col), y + static_cast<int>(H - 1 - row), fgColor);
            }
        }
    }
}
    
void BeeScene::render(PixelFramebuffer& fb) {
    fb.clear();
    updateAnimation();
    drawSprite(fb, roundf(characters_[0].x), roundf(characters_[0].y),
        *characters_[0].animation->frames[characters_[0].frameIndex], characters_[0].color);
}

void BeeScene::initCharacters() {
    characters_[0].x = 20.0f;
    characters_[0].y = 0.0f;
    characters_[0].color = c_.white;
    characters_[0].animation = &CharacterSprites::walkAnimation;
    characters_[0].frameIndex = 0;
    characters_[0].lastFrameMs = millis();
}
