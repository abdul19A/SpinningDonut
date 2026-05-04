#pragma once

#include <vector>
#include <algorithm>

#include "controls.hpp"
#include "rgb.hpp"


struct Triangle {
    Vec2 a;
    Vec2 b;
    Vec2 c;
    RgbArray col;
    float depth;
	Triangle() = default;
    Triangle(Vec2 a, Vec2 b, Vec2 c, RgbArray col, float depth) : a(a), b(b), c(c), col(col), depth(depth) {}
    Triangle(float ax, float ay, float bx, float by, float cx, float cy, RgbArray col) : a(ax, ay), b(bx, by), c(cx, cy), col(col), depth(0.f) {}
};

using TriangleBuffer = std::vector<Triangle>;
using IndexArray = std::array<size_t, 3>;

template <size_t N>
using IndexBuffer = std::array<IndexArray, N>;

bool compareTriangles(const Triangle& t1, const Triangle& t2);
void generatePixelBuffer(PixelBuffer& buf, TriangleBuffer& TriangleBuffer);
template <size_t N>
void generateTriangleBuffer(TriangleBuffer& triangleBuffer, const Vec3Buffer<N>& vec3buffer, const Vec2Buffer<N>& translatedBuffer, const IndexBuffer<2*N>& indexBuffer, const RgbBuffer<2*N>& rgbBuffer, Camera cam, const Vec3 lightSource) {
    triangleBuffer.clear();
    for (size_t i = 0; i < N*2; i++){
        IndexArray indexArray = indexBuffer[i];
		Vec2 screenP1 = translatedBuffer[indexArray[0]];
		Vec2 screenP2 = translatedBuffer[indexArray[1]];
        Vec2 screenP3 = translatedBuffer[indexArray[2]];
         
        if (!isInsideScreen(screenP1) &&
            !isInsideScreen(screenP2) &&
            !isInsideScreen(screenP3)
            ) continue; // early out

        Vec3 worldP1 = vec3buffer[indexArray[0]];
        Vec3 worldP2 = vec3buffer[indexArray[1]];
        Vec3 worldP3 = vec3buffer[indexArray[2]];

        if (isBehindScreen(worldP1) ||
            isBehindScreen(worldP2) ||
            isBehindScreen(worldP3)
            ) continue; // early out

		Vec3 triangleMidpoint = (worldP1 + worldP2 + worldP3) * 0.33333f;
        
		Vec3 camVector = triangleMidpoint - cam.pos;
        Vec3 normal = normalize( cross(worldP3 - worldP1, worldP2 - worldP1) );

		if (CAN_CULL_BACKFACE && dot(normal, camVector) < 0) continue; // backface culling

        Vec3 lightVector = normalize(lightSource - triangleMidpoint);
        float brightness = std::max(0.0f, dot(lightVector, normal)); // lighting (0-1)
        
        triangleBuffer.push_back(
            Triangle(
                screenP1,
                screenP2,
                screenP3,
                applyBrightness(rgbBuffer[i], brightness),
                triangleMidpoint.z       // sorting measure

            )
        );
    }
    std::sort(triangleBuffer.begin(), triangleBuffer.end(), compareTriangles);
}
