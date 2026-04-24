#include "rgb.hpp"

// rgbarray operators
bool compareRGB(const RgbArray& c1, const RgbArray& c2) {
        return c1[0] == c2[0] && 
               c1[1] == c2[1] && 
               c1[2] == c2[2];
}
void showRGBbuffer(std::string& ostring, const PixelBuffer& buf, const size_t w, const size_t h, const size_t& cap) {
    ostring.resize(cap);
    size_t offset = 0;
    offset += snprintf(&ostring[offset], cap - offset, "\033[H");
    for (size_t y = 0; y < h; ++y) {
        RgbArray prevPixel = buf[y * w]; // leftmost pixel
        RgbArray curPixel;
        size_t substringSize = PIXEL_TEXT_LENGTH;
        for (size_t x = 1; x < w; ++x) {
			// pixel at (x,y)
            curPixel = buf[y * w + x];
            if (compareRGB(prevPixel, curPixel)) {
                // if they are the same, add to counter and skip
                substringSize+=PIXEL_TEXT_LENGTH;
                continue;
            }
			// else, print the previous color block
			offset += snprintf(&ostring[offset], cap - offset, "\033[48;2;%d;%d;%dm%.*s", // minimize snprintf calls & terminal rehighliting with same color
                prevPixel[0],// r
                prevPixel[1],// g
                prevPixel[2],// b
                static_cast<int>(substringSize), // substring length
                SPACE_CSTR     // cstring
            );
			substringSize = PIXEL_TEXT_LENGTH; // reset substring size
			prevPixel = curPixel;
			// set background color using ANSI escape codes
        }
        offset += snprintf(&ostring[offset], cap - offset, "\033[48;2;%d;%d;%dm%.*s",
            curPixel[0],// r
            curPixel[1],// g
            curPixel[2],// b
            static_cast<int>(substringSize), // substring length
            SPACE_CSTR     // cstring
        );
        offset += snprintf(&ostring[offset], cap - offset, "\n");
    }
    std::cout.write(ostring.data(), offset);
    std::cout << "\033[0m";
}
void setBufferBlack(PixelBuffer& buf) {
    for (RgbArray& p : buf) {
        p = RgbArray{ 0, 0, 0, 255}; 
    }
}
void applyColor(RgbArray& dest, const RgbArray& src) {
    // simple alpha blending assuming src alpha is in src[3]
    float alpha = src[3]/255.f;
    for (size_t i = 0; i < 3; i++) {
        dest[i] = static_cast<uint8_t>(dest[i] * (1-alpha) + src[i] * alpha);
    }
}
RgbArray applyBrightness(const RgbArray& col, float t) {
    double l = 4.f * (t-0.5f)*(t-0.5f)*(t-0.5f) + 0.5f; // interpolator
    l = std::min(std::max(l, MIN_BRIGHTNESS), 1.0);
	RgbArray f, o;
    if (l < 0.5) {
        l *= 2.f;
        f = col;
		o = { 0,0,0, col[3] };
    } else {
        l = l * 2.f - 1.f;
        f = { 255, 255, 255, col[3] };
        o = col;
    };
    return RgbArray{
        static_cast<uint8_t>((f[0] - o[0]) * l + o[0]),
        static_cast<uint8_t>((f[1] - o[1]) * l + o[1]),
        static_cast<uint8_t>((f[2] - o[2]) * l + o[2]),
        col[3]
    };
    
}




