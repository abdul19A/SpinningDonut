#include <iostream>
#include <sstream>
#include <vector>
#include <array>
#include <chrono>
#include <thread>
#include <concepts>
#include <algorithm>
using rgbArray = std::array<uint8_t, 3>;
using pixelBuffer = std::vector<rgbArray>;
const std::string templateStr = "\033[48;2;255;255;255m  \[0m";

struct Point {
    float x;
    float y;
};
void showRGB(const pixelBuffer& buf, size_t w, size_t h) {
    std::ostringstream ss;
    ss << "\033[H"; // move cursor top
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const auto& p = buf[y * w + x];
            ss << "\033[48;2;" << int(p[0]) << ";" << int(p[1]) << ";" << int(p[2]) << "m  ";
        }
        ss << "\033[0m\n";
    }
    std::cout << ss.str() << std::flush;

}
void makeWhiteBuffer(pixelBuffer& buf) {
    for (auto& p : buf) {
        p = {255, 255, 255};
    }
}
auto getTriangleShaderLambda(const Point& a, const Point& b, const Point& c, const float aa=0.0) {
    return [&a, &b, &c, aa](rgbArray& arr, const float x, const float y) {
        // Barycentric technique
        float denom = (b.y - c.y) * (a.x - c.x) + (c.x - b.x) * (a.y - c.y);
        float alpha = ((b.y - c.y) * (x - c.x) + (c.x - b.x) * (y - c.y)) / denom;
        float beta = ((c.y - a.y) * (x - c.x) + (a.x - c.x) * (y - c.y)) / denom;
        float gamma = 1.0f - alpha - beta;
        
        if (alpha >= 0 && beta >= 0 && gamma >= 0) {
            arr = {
                static_cast<uint8_t>(alpha * 255),
                static_cast<uint8_t>(beta * 255),
                static_cast<uint8_t>(gamma * 255)
            };
        }
        else {
            float coverage = std::max(0.0f, std::min({ alpha, beta, gamma }) + aa);
			float brightness = std::clamp(coverage / aa, 0.0f, 1.0f) * 255;
            arr = {
                static_cast<uint8_t>(alpha * brightness),
                static_cast<uint8_t>(beta * brightness),
                static_cast<uint8_t>(gamma * brightness)
            };
        }
        };
}

auto getCircleShaderLamda(Point& p, float &r, const float aa = 0.0) {
    return [&p, &r, aa](rgbArray& arr, const float x, const float y) {
        constexpr float pi = 3.14159f;
        float dx = x - p.x;
        float dy = y - p.y;

        float dist = sqrtf(dx*dx+dy*dy);

        float coverage = 0.f;
        if (dist > r + aa) 
        {
            arr = { 0, 0, 0 };
            return;
        }
        if (dist > r)
        {
            coverage = 1.f-(dist - r)/aa/.5f;
		}
        else
        {
            coverage = 1.f;
        }
        float brightness = coverage * 255;
        float angle = atan2f(dy, dx);
        float red   = sin(angle + 2 * pi/3) * sin(angle + 2 * pi / 3);// std::sinf(atan2f(y - a.y, x - a.x) / (2 * pi));
        float green = sin(angle + 4 * pi/3) * sin(angle + 4 * pi / 3);// std::fmod(r + 0.33f, 1.0f);
        float blue  = sin(angle           ) * sin(angle             );//std::fmod(r + 0.67f, 1.0f);
        

        arr = {
                static_cast<uint8_t>(red * brightness),
                static_cast<uint8_t>(green * brightness),
                static_cast<uint8_t>(blue * brightness)
        };
        };
}
void makeGradientBuffer(pixelBuffer& buf, size_t w, size_t h, double t) {
	if (w < 2 || h < 2) return;
	float dx = 128.0f / (w - 1);
    float dy = 128.0f / (h - 1);
    uint8_t r, g, b;
    double offset = sin(t)*128;
    for (int i = 0; i < w; i++) {
        float x = static_cast<float>(i) / w;
        for (int j = 0; j < h; j++) {
            float y = static_cast<float>(j) / h;
            auto& p = buf[i * w + j];
            r = static_cast<uint8_t>(offset+x);
            g = static_cast < uint8_t>(255-offset+x);
            b = static_cast<uint8_t>(offset+y);
            p = {r , g , b};
        }
	}
}

template<typename Func>
requires std::invocable<Func, rgbArray&, float, float>
void makeBuffer(pixelBuffer& buf, size_t w, size_t h, Func func) {
    if (w < 2 || h < 2) return;
    for (float i = 0; i < h; i++) {
        float y = i/(h-1);
        for (float j = 0; j < w; j++) {
            float x = j/(w-1);
            auto& p = buf[static_cast<int>(i * w + j)];
            func(p, x, y);
        }
    }
}

void shader(rgbArray& p, float x, float y) {
    uint8_t r = static_cast<uint8_t>(x * 255);
    uint8_t g = static_cast<uint8_t>(y * 255);
    uint8_t b = 128;
    p = { r , g , b };
}

void informUserResize(size_t w) {
    std::cout << "please resize your terminal to fit all the dashes, then press any button when you are ready.\n";
    for (int i = 0; i < w; i++) {
        std::cout << "--";
	}
	std::cout << "\n";
	std::cin.get();
}


int main()
{   
    size_t w = 100;
    size_t h = 100;
    pixelBuffer obj(w*h);
    
    const int fps = 60;
    auto dt = std::chrono::duration<double>(1.0 / fps);
    auto next = std::chrono::high_resolution_clock::now() + dt;

	const float aa = 3.0f/std::min(w, h);
    Point triPts[3] = { { 0.5f, 0.1f }, { 0.1f, 0.9f }, { 0.9f, 0.9f } };
	auto triangleLamda = getTriangleShaderLambda(triPts[0], triPts[1], triPts[2], aa);
	Point center{ 0.5f, 0.5f };
	float radius = 0.5f;
	auto circleLamda = getCircleShaderLamda(center, radius, aa);
    
    informUserResize(w);
	

    std::cout << "\033[?1049h"; // alternate buffer
    std::cout << "\033[?25l";   // hide cursor
    float t = 0.0f;
    while (true) {
        std::cout << "\033[H"; // move cursor top-left
        makeBuffer(obj, w, h, triangleLamda);
        showRGB(obj, w, h);
        std::this_thread::sleep_until(next);
		std::cout << 1.0f/dt.count() << "\n";
        next += dt;
		t += 0.1f;
        triPts[0] = { 0.5f + 0.1f * cos(t), 0.1f + 0.1f * sin(t) };
        triPts[1] = { 0.1f + 0.1f * cos(t), 0.9f + 0.1f * sin(t) };
        triPts[2] = { 0.9f + 0.1f * cos(t), 0.9f + 0.1f * sin(t) };
    }

    std::cout << "\033[?25h";   // show cursor
    std::cout << "\033[?1049l"; // restore buffer
}   
