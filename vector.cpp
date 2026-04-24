// vec3 operators
#include "vector.hpp"

Vec3 operator-(const Vec3& lhs, const Vec3& rhs) {
    return Vec3{ lhs.x - rhs.x, lhs.y - rhs.y, lhs.z - rhs.z };
}
Vec3 operator+(const Vec3& lhs, const Vec3& rhs) {
    return Vec3{ lhs.x + rhs.x, lhs.y + rhs.y, lhs.z + rhs.z };
}
Vec3 operator*(const Vec3& lhs, float rhs) {
    return Vec3{ lhs.x * rhs, lhs.y * rhs , lhs.z * rhs };
}
Vec3 operator*(float lhs, const Vec3& rhs) {
    return Vec3{ lhs * rhs.x, lhs * rhs.y , lhs * rhs.z };
}
float dot(const Vec3& a, const Vec3& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}
Vec3 cross(const Vec3& a, const Vec3& b) {
    return Vec3{
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x
    };
}

Vec3 normalize(Vec3 obj) {
    return 1.f / sqrtf(dot(obj, obj)) * obj;
}
bool isBehindScreen(Vec3 pt) {
    return pt.z < 0;
}

// vec2 operators
Vec2 operator+(const Vec2& lhs, const Vec2& rhs) {
    return Vec2{ lhs.x + rhs.x, lhs.y + rhs.y};
}
Vec2 operator-(const Vec2& lhs, const Vec2& rhs) {
    return Vec2{ lhs.x - rhs.x, lhs.y - rhs.y };
}
Vec2 operator*(const Vec2& lhs, float rhs) {
    return Vec2{ lhs.x * rhs, lhs.y * rhs};
}
Vec2 operator*(float lhs, const Vec2& rhs) {
    return Vec2{ lhs * rhs.x, lhs * rhs.y };
}
bool isInsideScreen(Vec2 pt) {
    return !(pt.x < 0.f || pt.x > 1.f || pt.y < 0.f || pt.y > 1.f);
}
float dot(const Vec2& a, const Vec2& b) {
    return a.x * b.x + a.y * b.y;
}
Vec2 normalize(Vec2 obj) {
    return 1.f / sqrtf(dot(obj, obj)) * obj;
}
float sgnArea(const Vec2& a, const Vec2& b) {
	return a.x * b.y - a.y * b.x;
}