#include <random>
#include "vector.hpp"
#include "triangle.hpp"
#include "controls.hpp"

extern const size_t seed; 
// random initializations
inline std::minstd_rand rng(67);
inline std::uniform_int_distribution<int> sprinkle(0, numSprinkleColors - 1);
inline std::uniform_real_distribution<float> chance(0, 1);


RgbArray getDonutColor(Vec3 point);

template<size_t nVertBig, size_t nVertSmall>
Vec3Buffer <nVertBig*nVertSmall  > generateDonutPointBuffer(float bigR, float smallR) {
    float dthetaBig = 2 * 3.14159f / nVertBig;
    float dthetaSmall = 2 * 3.14159f / nVertSmall;
    Vec3Buffer<nVertBig* nVertSmall> points{};
    for (size_t i = 0; i < nVertBig; i++)
    {
        for (size_t j = 0; j < nVertSmall; j++)
        {
            
            // storing 
            float cosB = cosf(dthetaBig * i);
            float sinB = sinf(dthetaBig * i);
            float cosS = cosf(dthetaSmall * j);
            float sinS = sinf(dthetaSmall * j);

            // using spherical coordinates
            points[i * nVertSmall + j] = Vec3(
                bigR * cosB + smallR * cosB * cosS,
                bigR * sinB + smallR * sinB * cosS,
                smallR * sinS
            );
        }
    }
    return points;
}
// creates the donut index buffer
template<size_t nVertBig, size_t nVertSmall>
IndexBuffer<nVertBig*nVertSmall*2> generateDonutIndexBuffer() {
    IndexBuffer<nVertBig* nVertSmall * 2> indexBuffer{};
    for (size_t i = 0; i < nVertBig; i++)
    {
        for (size_t j = 0; j < nVertSmall; j++)
        {
            size_t tl =   i *                  nVertSmall +  j;
            size_t tr = ((i + 1) % nVertBig) * nVertSmall +  j;
            size_t bl =   i *                  nVertSmall + (j + 1) % nVertSmall;
            size_t br = ((i + 1) % nVertBig) * nVertSmall + (j + 1) % nVertSmall;

            size_t quadIndex = i * nVertSmall + j;

            indexBuffer[quadIndex * 2    ] = { tl, tr, bl };
            indexBuffer[quadIndex * 2 + 1] = { tr, br, bl };
        }
    }
    return indexBuffer;
}
// creates the rgb buffer for the donut
template<size_t nVertBig, size_t nVertSmall>
RgbBuffer<nVertBig*nVertSmall*2> generateDonutRgbBuffer(const Vec3Buffer<nVertBig* nVertSmall>& points) {
    RgbBuffer<nVertBig* nVertSmall * 2> rgbBuffer{};
    for (size_t i = 0; i < nVertBig; i++)
    {
        for (size_t j = 0; j < nVertSmall; j++)
        {
            size_t quadindex = i * nVertSmall + j;
            rgbBuffer[quadindex * 2    ] = getDonutColor(points[quadindex]);
            rgbBuffer[quadindex * 2 + 1] = getDonutColor(points[quadindex]); // from same point, is changable
        }
    }
    return rgbBuffer;
}
// translates and rotates the donut points
template<size_t N>
void translateDonut(const Vec3Buffer<N> donut3dBuffer, Vec3Buffer<N>& translatedBuffer, const Vec3& center, const float thetaX=0.f, const float thetaY=0.f, const float thetaZ=0.f) {
    
    for (size_t i = 0; i < N; i++) {
        const Vec3 &p = donut3dBuffer[i];
        Vec3 v = p;
        // about x
        float  otv = v.y; // old temperary value
        v.y = v.y * cosf(thetaX) - v.z * sinf(thetaX);
        v.z = otv * sinf(thetaX) + v.z * cosf(thetaX);

        // about y
        otv = v.x;
        v.x = v.x * cosf(thetaY) + v.z * sinf(thetaY);
        v.z = -otv * sinf(thetaY) + v.z * cosf(thetaY);

        // about z 
        otv = v.x;
        v.x = v.x * cosf(thetaZ) - v.y * sinf(thetaZ);
        v.y = otv * sinf(thetaZ) + v.y * cosf(thetaZ);

        v.x += center.x;
        v.y += center.y;
        v.z += center.z;

        translatedBuffer[i] = v;
    }
}
// projects the translated donut points into 2d space
template<size_t numPoints>
void projectDonut(Vec2Buffer<numPoints>& translatedBuffer, const Vec3Buffer<numPoints>& vec3buffer, const Camera cam) {
    for (size_t i = 0; i < numPoints; i++) {
        Vec3 v = vec3buffer[i];

        float dz = cam.pos.z - v.z;
        if (dz == 0.f) dz = 0.0001f; // invalid z value
        
        float ratio = cam.pos.z / dz;
        translatedBuffer[i] = Vec2(
            (cam.pos.x - v.x) * ratio + 0.5f,
            (cam.pos.y - v.y) * ratio + 0.5f
        ); //                        centered
    }
}
