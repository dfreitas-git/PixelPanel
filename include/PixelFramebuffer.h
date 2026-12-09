
#pragma once

#include <Arduino.h>
#include <colors.h>
#include <renderTypes.h>

constexpr int PANEL_WIDTH  = 30;
constexpr int PANEL_HEIGHT = 30;

class PixelFramebuffer {
public:
    void clear();
    void setPixel(int x, int y, uint8_t r, uint8_t g, uint8_t b);
    void setPixel(int x, int y, const MyRGB &color);
    MyRGB getPixel(int x, int y) const;
    MyRGB* data();
    const MyRGB* data() const;

private:
    MyRGB pixels[PANEL_HEIGHT][PANEL_WIDTH]{};
};