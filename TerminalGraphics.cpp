#include <iostream>
#include <sstream>
#include <vector>
#include <array>
#include <concepts>
#include <algorithm>
#include <chrono>
#include <thread>
#include <random>

const int WIDTH = 150;
const int HEIGHT = 150;
const float MIN_BRIGHTNESS = 0.1f;
const float DX = 1.0f / WIDTH;
const float DY = 1.0f / HEIGHT;
const float CX = DX / 2;
const float CY = DY / 2;
const float maxPixelSize = 1.f / (std::max(WIDTH, HEIGHT));
const float sprinklePercentage = 0.05f;
unsigned int seed = 100;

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

using RgbArray = std::array<uint8_t, 4>;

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

struct Camera {
    Vec3 pos;
    float fov;
    Camera(Vec3 pos, float fov) : pos(pos), fov(fov) {}
};

template <size_t N>
using RgbBuffer = std::array<RgbArray, N>;

using PixelBuffer = std::array<RgbArray, WIDTH * HEIGHT>;

using IndexArray = std::array<size_t, 3>;

using TriangleArray = std::vector<Triangle>;

template <size_t N>
using IndexBuffer = std::array<IndexArray, N>;

template <size_t N>
using Vec3Buffer = std::array<Vec3, N>;

template <size_t N>
using Vec2Buffer = std::array<Vec2, N>;


const std::string pixelTemplateStr = "\033[48;2;255;255;255m  ";
const std::string endlnTemplateStr = "\n";
constexpr float pi = 3.14159f;

constexpr int numSprinkles = 6;
const std::array<RgbArray, numSprinkles> sprinkleColors = {
    RgbArray{ 6, 181, 131, 255 },
    RgbArray{ 239, 221, 0, 255 },
    RgbArray{ 249, 159, 13, 255 },
    RgbArray{ 156, 47, 188, 255 },
    RgbArray{ 227, 4, 39, 255 },
    RgbArray{ 9, 148, 227, 255 }
};

std::minstd_rand rng(seed);
std::uniform_int_distribution<int> sprinkle(0, numSprinkles-1);
std::uniform_real_distribution<float> chance(0, 1);

bool isInsideScreen(Vec2 pt) {
    return !(pt.x < 0.f || pt.x > 1.f || pt.y < 0.f || pt.y > 1.f);
}
bool isBehindScreen(Vec3 pt) {
    return pt.z < 0;
}
bool compareTriangles(const Triangle& t1, const Triangle& t2) {
    return t1.depth > t2.depth; // farthest to nearest
}

RgbArray operator*(const RgbArray& lhs, float rhs) {
    return RgbArray{
    static_cast<uint8_t>(rhs * lhs[0]),
    static_cast<uint8_t>(rhs * lhs[1]),
    static_cast<uint8_t>(rhs * lhs[2]),
                               lhs[3]
    };
}
// rgb brightness operator
RgbArray operator*(float lhs, const RgbArray& rhs) {
    return RgbArray{
    static_cast<uint8_t>(lhs * rhs[0]),
    static_cast<uint8_t>(lhs * rhs[1]),
    static_cast<uint8_t>(lhs * rhs[2]),
                               rhs[3]
    };
}
// p3 operators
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

// p2 operators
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
float dot(const Vec2& a, const Vec2& b) {
    return a.x * b.x + a.y * b.y;
}
Vec2 normalize(Vec2 obj) {
    return 1.f / sqrtf(dot(obj, obj)) * obj;
}
float sgnArea(const Vec2& a, const Vec2& b) {
	return a.x * b.y - a.y * b.x;
}

// creates string to output from rgb buffer
void makeRGBstring(std::string& ostring, const PixelBuffer& buf, size_t w, size_t h) {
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
// resets the rgb buffer
void setBufferBlack(PixelBuffer& buf) {
    for (auto& p : buf) {
        p = { 0, 0, 0, 0 }; 
    }
}
// blends alpha values

void applyColor(RgbArray& dest, const RgbArray& src) {
    // simple alpha blending assuming src alpha is in src[3]
    float alpha = src[3] / 255.0f;
    for (size_t i = 0; i < 3; i++) {
        dest[i] = static_cast<uint8_t>(dest[i] * (1 - alpha) + src[i] * alpha);
    }

}
// creates a bounding box to loop over for each triangle
void applyTriangleShader(PixelBuffer& buf, TriangleArray& triangleArray)
{   
    size_t idx = 0;
    for (const Triangle &tri: triangleArray) {
        // bounding box 
		int minX = static_cast<int>(          ( std::min({ tri.a.x, tri.b.x, tri.c.x }) * WIDTH) );  // finds minx while flooring (not using floor for speed)
        int maxX = static_cast<int>(std::ceil ( std::max({ tri.a.x, tri.b.x, tri.c.x }) * WIDTH) );
        int minY = static_cast<int>(          ( std::min({ tri.a.y, tri.b.y, tri.c.y }) * HEIGHT) );
        int maxY = static_cast<int>(std::ceil ( std::max({ tri.a.y, tri.b.y, tri.c.y }) * HEIGHT) );

		// stored precomputations
        float denom = (tri.b.y - tri.c.y) * (tri.a.x - tri.c.x) + (tri.c.x - tri.b.x) * (tri.a.y - tri.c.y);
		// The denominator is negative when the triangle is wound clockwise, which is what we want for our coordinate system
		// make sure the alpha, beta, gamma tests are consistent with that
        float v1 = (tri.b.y - tri.c.y)
            , v2 = (tri.c.x - tri.b.x)
            , v3 = (tri.c.y - tri.a.y)
			, v4 = (tri.a.x - tri.c.x);

        if (maxX < 0 || minX >= WIDTH || maxY < 0 || minY >= HEIGHT) continue;
        if (denom == 0) continue; //early outs

        for (int iy = minY; iy < maxY; iy++) {
            float y = iy * DY + CY;
            for (int ix = minX; ix < maxX; ix++) {
                float x = ix * DX + CX;
                float alpha = v1 * (x - tri.c.x) + v2 * (y - tri.c.y);
                if (alpha >= 0) continue;

                float beta = v3 * (x - tri.c.x) + v4 * (y - tri.c.y);
                if (beta >= 0) continue;

				if (beta >= 0 || beta + alpha < denom) continue;

                buf[iy * WIDTH + ix] = tri.col;
                

            }
		}
    }
}
// gets the colors for a pink sprinkle donut
RgbArray getDonutColor(Vec3 point) {
    if (point.z > 0.f) {
        return RgbArray{ 223, 140, 67, 255 };
	}
    // donut frosting and sprinkles
    if (chance(rng) <= sprinklePercentage) {
        return sprinkleColors[sprinkle(rng)];
    }
    return RgbArray{ 255, 0, 255, 255 };
}
// creates the unmodified and untranslated donut points, creates 

template<size_t nVertBig, size_t nVertSmall>
Vec3Buffer <nVertBig*nVertSmall  > generateDonutPointBuffer(float bigR, float smallR)
{
    float dthetaBig = 2 * pi / nVertBig;
    float dthetaSmall = 2 * pi / nVertSmall;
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
template<size_t nVertBig, size_t nVertSmall>
IndexBuffer<nVertBig*nVertSmall*2> generateDonutIndexBuffer()
{
    IndexBuffer<nVertBig* nVertSmall * 2> indexBuffer{};
    for (size_t i = 0; i < nVertBig; i++)
    {
        for (size_t j = 0; j < nVertSmall; j++)
        {
            size_t tl = i * nVertSmall + j;
            size_t tr = ((i + 1) % nVertBig) * nVertSmall + j;
            size_t bl = i * nVertSmall + (j + 1) % nVertSmall;
            size_t br = ((i + 1) % nVertBig) * nVertSmall + (j + 1) % nVertSmall;
            indexBuffer[(i * nVertSmall + j) * 2] = { tl, tr, bl };
            indexBuffer[(i * nVertSmall + j) * 2 + 1] = { tr, br, bl };
        }
    }
    return indexBuffer;
}
template<size_t nVertBig, size_t nVertSmall>
RgbBuffer<nVertBig*nVertSmall*2> generateDonutRgbBuffer(const Vec3Buffer<nVertBig* nVertSmall>& points)
{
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

template<size_t N>
void translateDonut(const Vec3Buffer<N> donut3dBuffer, Vec3Buffer<N>& translatedBuffer,
                 const Vec3& center, const float thetaX=0.f, const float thetaY=0.f, const float thetaZ=0.f)
{
    if (thetaX == 0.f && thetaY == 0.f && thetaZ == 0.f) return;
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
template <size_t N>
void generateTriangleArray(TriangleArray& triangleArray, 
                           const Vec3Buffer<N>& vec3buffer, const Vec2Buffer<N>& translatedBuffer,
                           const IndexBuffer<2*N>& indexBuffer, const RgbBuffer<2*N>& rgbBuffer,
                           Camera cam, const Vec3 lightSource)
{
    triangleArray.clear();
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
		if (dot(normal, camVector) < 0) continue; // backface culling

        Vec3 lightVector = normalize(lightSource - triangleMidpoint);
        float brightness = std::max(MIN_BRIGHTNESS, dot(lightVector, normal) );
        triangleArray.push_back(
            Triangle(
                screenP1,
                screenP2,
                screenP3,
                rgbBuffer[i] * brightness, 
                triangleMidpoint.z       // sorting measure
            )
        );
    }
    std::sort(triangleArray.begin(), triangleArray.end(), compareTriangles);
}

void informUserResize(size_t w, size_t h) {
    std::cout << "please resize your terminal to fit all the dashes, then press any button when you are ready.\n";
    for (size_t i = 0; i < w; i++) {
        std::cout << "--";
	}
    std::cin.get();
    std::cout << "please calibrate the height too, press enter to show, and enter again when you are ready";
    std::cin.get();
    for (size_t j = 0; j < w; j++) {
        std::cout << "\n|||";
    }
	std::cout << "\n ";
	std::cin.get();
}

Vec3 getCameraPoint(float fov, float resx=1.f) {
    if (fov == 0) {
		// orthographic projection
        return Vec3{ 0.f, 0.f, -10000.f };
    }
    float fovRad = fov * (pi / 180.f);
    float z = resx / tanf(fovRad / 2);
    return Vec3{0.f, 0.f, -z};
}

int main()
{   
    PixelBuffer obj;
    setBufferBlack(obj);
    std::string terminalString;
    const size_t max_str_size = WIDTH * HEIGHT * pixelTemplateStr.size() + HEIGHT * endlnTemplateStr.size();
	terminalString.resize(max_str_size); // preallocate enough space
    const int fps = 60;

    // ----- donut vars
	constexpr size_t nVertBig = 100;
    constexpr size_t nVertSmall = 20;
    constexpr size_t nPoints = nVertBig * nVertSmall;
    constexpr float rbig = 0.2f;
    constexpr float rsmall = 0.1f;

	const int fov = 100;
    const Vec3 camPoint = getCameraPoint(fov);

	Camera cam{ camPoint, static_cast<float>(fov) };
    Vec3 lightSource{ -1000.f, -1000.f, 1000.f };

 
    Vec3 standingPoints3d[nPoints];
    Vec3 changingPoints3d[nPoints];
    Vec2 points2d[nPoints];

    TriangleArray donutTriangleArray;
    donutTriangleArray.reserve(nPoints); // maximum number of triangles to be rendered is half the amount of triangles

    Vec3 donutCenter(0.f, 0.f, 0.62f);

    const Vec3Buffer donutPointBuffer = generateDonutPointBuffer<nVertBig, nVertSmall>(rbig, rsmall);
    const IndexBuffer donutIndexBuffer = generateDonutIndexBuffer<nVertBig, nVertSmall>();
    const RgbBuffer donutRgbBuffer = generateDonutRgbBuffer<nVertBig, nVertSmall>(donutPointBuffer);

    Vec3Buffer<nPoints> donutTranslatedPoints;
    Vec2Buffer<nPoints> donutProjectedPoints;
	// ----- end donut vars

    informUserResize(WIDTH, HEIGHT);
    float t = 0.0f;
	double dt = 0.0f;
    auto lastTime = std::chrono::high_resolution_clock::now();
    std::cout << "\033[?25l"; // hide mouse
    std::cout << "\033[0m";  

    size_t maxval = 0;
    while (true) {
        t += 0.05f;
        donutCenter.x = 0.25f*cosf(t * 0.5f);
        donutCenter.y = 0.25f*sinf(t * 0.5f);

        setBufferBlack(obj);
        translateDonut(donutPointBuffer, donutTranslatedPoints, donutCenter, t * 0.3f, t * 0.2f, t * 0.4f);
		projectDonut(donutProjectedPoints, donutTranslatedPoints, cam);
        generateTriangleArray(donutTriangleArray, donutTranslatedPoints, donutProjectedPoints, donutIndexBuffer, donutRgbBuffer, cam, lightSource);
        
        applyTriangleShader(obj, donutTriangleArray);
        makeRGBstring(terminalString, obj, WIDTH, HEIGHT);

        std::cout << "\033[H";
		std::cout << std::flush << terminalString;

    }

    std::cout << "\033[ ?25h";   // show cursor
    std::cout << "\033[?1049l"; // restore buffer
}   
