#pragma once

#include <array>
#include <math.h>

struct Vec3 {
    float x = 0.f;
    float y = 0.f;
    float z = 0.f;
	Vec3() = default;
    Vec3(float x, float y, float z) : x(x), y(y), z(z) {};
};

struct Vec2 {
    float x = 0.f;
    float y = 0.f;
    Vec2() = default;
    Vec2(float x, float y) : x(x), y(y) {}
    Vec2(Vec3 pt) : x(pt.x), y(pt.y) {}
};

template <size_t N>
using Vec3Buffer = std::array<Vec3, N>;

template <size_t N>
using Vec2Buffer = std::array<Vec2, N>;

// vec3 operators
Vec3 operator-(const Vec3& lhs, const Vec3& rhs);
Vec3 operator+(const Vec3& lhs, const Vec3& rhs);
Vec3 operator*(const Vec3& lhs, float rhs);
Vec3 operator*(float lhs, const Vec3& rhs);
float dot(const Vec3& a, const Vec3& b);
Vec3 cross(const Vec3& a, const Vec3& b);
Vec3 normalize(Vec3 obj);
bool isBehindScreen(Vec3 pt);
// vec2 operators
Vec2 operator+(const Vec2& lhs, const Vec2& rhs);
Vec2 operator-(const Vec2& lhs, const Vec2& rhs);
Vec2 operator*(const Vec2& lhs, float rhs);
Vec2 operator*(float lhs, const Vec2& rhs);
bool isInsideScreen(Vec2 pt);
float dot(const Vec2& a, const Vec2& b);
Vec2 normalize(Vec2 obj);
float sgnArea(const Vec2& a, const Vec2& b);