#include <iostream>
#include <sstream>
#include <vector>
#include <array>
#include <concepts>
#include <algorithm>
#include <chrono>
#include <thread>

using rgbArray = std::array<uint8_t, 3>;
using pixelBuffer = std::vector<rgbArray>;
const std::string pixelTemplateStr = "\033[48;2;255;255;255m  ";
const std::string endlnTemplateStr = "\n";
struct Point {
    float x;
    float y;
};
void showRGB2(const pixelBuffer& buf, size_t w, size_t h) {
    std::cout << "\033[H"; // move mouse top left to draw again
    std::ostringstream ss;
    for (uint8_t y = 0; y < h; ++y) {
        for (uint8_t x = 0; x < w; ++x) {
            const auto& p = buf[y * w + x];
            ss << "\033[48;2;" << int(p[0]) << ";" << int(p[1]) << ";" << int(p[2]) << "m  ";
        }
        ss << "\033[0m\n"; // new line

    }
    std::cout << ss.str() << std::flush;
    
}
void buildRGB(std::string& ostring, const pixelBuffer& buf, size_t w, size_t h) {
	size_t offset = 0;
    for (size_t y = 0; y < h; ++y) {
        for (size_t x = 0; x < w; ++x) {
            const auto& p = buf[y * w + x];
            offset += snprintf(&ostring[offset], ostring.size() - offset,
                "\033[48;2;%d;%d;%dm  ", p[0], p[1], p[2]);
        }
        offset += snprintf(&ostring[offset], ostring.size() - offset, "\n");
    }
    offset += snprintf(&ostring[offset], ostring.size() - offset, "\033[0m\n");
    
    ostring.resize(offset);
}
void makeWhiteShader(pixelBuffer& buf) {
    for (auto& p : buf) {
        p = {255, 255, 255};
    }
}
auto getTriangleShaderLambda(const Point& a, const Point& b, const Point& c, const float aa=0.0) {
    return [&a, &b, &c, aa](rgbArray& arr, const float x, const float y) {
        // Barycentric technique
        float denom = (b.y - c.y) * (a.x - c.x) + (c.x - b.x) * (a.y - c.y);
        if (denom == 0.0) {
            denom = 0.1f;
        }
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
                static_cast<uint8_t>(abs(alpha * brightness)),
                static_cast<uint8_t>(abs(beta * brightness)), // weird proccessor specifications, x86 setst it to max while ARM64 clamps it to 0
                static_cast<uint8_t>(abs(gamma * brightness)) // best thing to do is abs before casting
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
    for (size_t i = 0; i < w; i++) {
        float x = static_cast<float>(i) / w;
        for (size_t j = 0; j < h; j++) {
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
    std::string terminalString;
    const size_t max_str_size = w * h * pixelTemplateStr.size() + h * endlnTemplateStr.size();
	terminalString.resize(max_str_size); // preallocate enough space
    const int fps = 60;
	const float aa = 3.0f/std::min(w, h);

    Point triPts[3] = { { 0.5f, 0.1f }, { 0.1f, 0.9f }, { 0.9f, 0.9f } };
	auto triangleLamda = getTriangleShaderLambda(triPts[0], triPts[1], triPts[2], aa);

	Point center{ 0.5f, 0.5f };
	float radius = 0.5f;
	auto circleLamda = getCircleShaderLamda(center, radius, aa);
    
    informUserResize(w);
    
    float t = 0.0f;
	double dt = 0.0f;
    auto lastTime = std::chrono::high_resolution_clock::now();

    std::cout << "\033[?25l"; // hide mouse
    std::cout << "\033[0m"; 
    while (true) {
		auto curTime = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double> delta = curTime - lastTime;
        lastTime = curTime;
        dt = delta.count();
		
        makeBuffer(obj, w, h, shader);
        buildRGB(terminalString, obj, w, h);
        std::cout << "\033[H";
		std::cout << std::flush << terminalString;
        std::cout << "FPS: " << int(1.0f / dt) << "        \n";

    }

    std::cout << "\033[?25h";   // show cursor
    std::cout << "\033[?1049l"; // restore buffer
}   
