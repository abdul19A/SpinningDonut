#pragma once

#include <chrono>
#include <iostream>

#include "vector.hpp"

using timer = std::chrono::high_resolution_clock;
using timePoint = std::chrono::time_point<std::chrono::high_resolution_clock>;
using duration = std::chrono::duration<double>;

struct Camera {
    Vec3 pos;
    float fov;
    Camera(Vec3 pos, float fov) : pos(pos), fov(fov) {}
};

void informUserResize(size_t w, size_t h);
Vec3 getCameraPoint(float fov, float resx);
void startTerminal();
void endTerminal();