#pragma once

#include <array>
#include <string>
#include <iostream>
#include <cstdint>
#include <cmath>

inline constexpr int WIDTH = 150;
inline constexpr int HEIGHT = 150;
inline const float PIXEL_WIDTH = 1.0f / WIDTH;
inline const float PIXEL_HEIGHT = 1.0f / HEIGHT;
inline const float PIXEL_MID_X = PIXEL_WIDTH / 2;
inline const float PIXEL_MID_Y = PIXEL_HEIGHT / 2;
inline const size_t PIXEL_TEXT_LENGTH = 2;
inline const size_t PIXELS_PER_LINE = WIDTH * PIXEL_TEXT_LENGTH;
inline const double MIN_BRIGHTNESS = 0.2;
inline constexpr uint8_t STARTING_ALPHA = 255;
inline const bool CAN_CULL_BACKFACE = STARTING_ALPHA == 255;

inline const std::string pixelTemplateStr = "\033[48;2;255;255;255m  ";
inline const std::string lineEndTemplateStr = "\n";
inline const std::string stringEndTemplateStr = "\033[0m\n";
inline const size_t TEMPLATE_STR_SIZE = pixelTemplateStr.size();
inline const size_t MAX_STR_SIZE = WIDTH * HEIGHT * pixelTemplateStr.size() + HEIGHT * lineEndTemplateStr.size() + stringEndTemplateStr.size();

using RgbArray = std::array<uint8_t, 4>;

template <size_t N>
using RgbBuffer = std::array<RgbArray, N>;

using PixelBuffer = std::array<RgbArray, WIDTH * HEIGHT>;

inline constexpr float sprinklePercentage = 0.05f;
inline constexpr int numSprinkleColors = 6;
inline const std::array<RgbArray, numSprinkleColors> sprinkleColors = {
    RgbArray{ 6, 181, 131,  STARTING_ALPHA },
    RgbArray{ 239, 221, 0,  STARTING_ALPHA },
    RgbArray{ 249, 159, 13, STARTING_ALPHA },
    RgbArray{ 156, 47, 188, STARTING_ALPHA },
    RgbArray{ 227, 4, 39,   STARTING_ALPHA },
    RgbArray{ 9, 148, 227,  STARTING_ALPHA }
};

bool compareRGB(const RgbArray& c1, const RgbArray& c2);

void showRGBbuffer(std::string& ostring, const PixelBuffer& buf, const size_t w, const size_t h, const size_t& cap);
void setBufferBlack(PixelBuffer& buf);

void applyColor(RgbArray& dest, const RgbArray& src);
RgbArray applyBrightness(const RgbArray& col, float t);

// space making
constexpr auto generateLongSpace() {
    std::array<char, WIDTH * 2> longSpace{};
    for (size_t i = 0; i < WIDTH*2; i++) {
        longSpace[i] = ' ';
	}
    return longSpace;
}

inline const std::string SpaceStr(WIDTH * PIXEL_TEXT_LENGTH + 1, ' ');
inline const char* SPACE_CSTR = SpaceStr.c_str();

