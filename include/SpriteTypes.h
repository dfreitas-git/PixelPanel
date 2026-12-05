
#pragma once

#include <stdint.h>

namespace CharacterSprites {

    constexpr int WIDTH = 13;
    constexpr int HEIGHT = 22;

    using Sprite = char[HEIGHT][WIDTH + 1];

    struct Animation {
        const Sprite* const* frames;
        uint8_t frameCount;
        uint16_t framePeriodMs;
        bool loop;
    };
}

namespace BackgroundSprites {

    constexpr int WIDTH = 21;
    constexpr int HEIGHT = 30;

    using Sprite = char[HEIGHT][WIDTH + 1];

}