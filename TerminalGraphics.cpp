#include <iostream>
#include <sstream>
#include <vector>
#include <array>
#include <concepts>
#include <algorithm>
#include <chrono>
#include <thread>
#include <random>

constexpr int WIDTH = 150;
const int HEIGHT = 150;
const double MIN_BRIGHTNESS = 0.2;

const float PIXEL_WIDTH = 1.0f / WIDTH;
const float PIXEL_HEIGHT = 1.0f / HEIGHT;
const float PIXEL_MID_X = PIXEL_WIDTH / 2;
const float PIXEL_MID_Y = PIXEL_HEIGHT / 2;
const size_t PIXEL_TEXT_LENGTH = 2; // each pixel is represented by two characters in terminal
const size_t PIXELS_PER_LINE = WIDTH * PIXEL_TEXT_LENGTH;

const std::string SpaceStr(WIDTH* PIXEL_TEXT_LENGTH + 1, ' '); // pre generated space string for terminal output , +1 for added safety
const char* SPACE_CSTR = SpaceStr.data();

constexpr uint8_t STARTING_ALPHA = 255; // starting alpha for all colors, must toggle backface culling
const bool CAN_CULL_BACKFACE = STARTING_ALPHA == 255; // backface culling only works with opaque objects

const size_t seed = 67; // random seed for sprinkle generation, i chose 67 arbitrarily

const float FOV = 90;

// long space generation for terminal output
//constexpr auto LONG_SPACE_ARRAY = generateLongSpace();
//const char* longSpace = LONG_SPACE_ARRAY.data();

// type definitions
using timer = std::chrono::high_resolution_clock;

using timePoint = std::chrono::time_point<std::chrono::high_resolution_clock>;

using duration = std::chrono::duration<double>;

using RgbArray = std::array<uint8_t, 4>;

using IndexArray = std::array<size_t, 3>;

// struct definitions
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

// type definitions for buffers 
using TriangleBuffer = std::vector<Triangle>;

template <size_t N>
using RgbBuffer = std::array<RgbArray, N>;

using PixelBuffer = std::array<RgbArray, WIDTH * HEIGHT>;

template <size_t N>
using IndexBuffer = std::array<IndexArray, N>;

template <size_t N>
using Vec3Buffer = std::array<Vec3, N>;

template <size_t N>
using Vec2Buffer = std::array<Vec2, N>;

// terminal output templates for size measuring
const std::string pixelTemplateStr = "\033[48;2;255;255;255m  ";
const std::string lineEndTemplateStr = "\n";
const std::string stringEndTemplateStr = "\033[0m\n";
const size_t TEMPLATE_STR_SIZE = pixelTemplateStr.size();
const size_t MAX_STR_SIZE = WIDTH * HEIGHT * pixelTemplateStr.size() + HEIGHT * lineEndTemplateStr.size() + stringEndTemplateStr.size();
constexpr float pi = 3.14159f; 

// sprinkle constants and colors
const float sprinklePercentage = 0.05f;
constexpr int numSprinkleColors = 6;
const std::array<RgbArray, numSprinkleColors> sprinkleColors = {
    RgbArray{ 6, 181, 131,  STARTING_ALPHA },
    RgbArray{ 239, 221, 0,  STARTING_ALPHA },
    RgbArray{ 249, 159, 13, STARTING_ALPHA },
    RgbArray{ 156, 47, 188, STARTING_ALPHA },
    RgbArray{ 227, 4, 39,   STARTING_ALPHA },
    RgbArray{ 9, 148, 227,  STARTING_ALPHA }
};

// random initializations
std::minstd_rand rng(seed);
std::uniform_int_distribution<int> sprinkle(0, numSprinkleColors -1);
std::uniform_real_distribution<float> chance(0, 1);

// triangle operators
bool compareTriangles(const Triangle& t1, const Triangle& t2) {
    return t1.depth > t2.depth; // farthest to nearest
}
// rgbarray operators
bool compareRGB(const RgbArray& c1, const RgbArray& c2) {
        return c1[0] == c2[0] && 
               c1[1] == c2[1] && 
               c1[2] == c2[2];
    }

// vec3 operators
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
// 
constexpr auto generateLongSpace() {
    std::array<char, WIDTH * 2> longSpace{};
    for (size_t i = 0; i < WIDTH*2; i++) {
        longSpace[i] = ' ';
	}
    return longSpace;
}
// creates string to output from rgb buffer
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
                substringSize, // substring length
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
            substringSize, // substring length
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
// blends alpha values

void applyColor(RgbArray& dest, const RgbArray& src) {
    // simple alpha blending assuming src alpha is in src[3]
    float alpha = src[3]/255.f;
    for (size_t i = 0; i < 3; i++) {
        dest[i] = static_cast<uint8_t>(dest[i] * (1-alpha) + src[i] * alpha);
    }

}
// creates a bounding box to loop over for each triangle
void generatePixelBuffer(PixelBuffer& buf, TriangleBuffer& TriangleBuffer)
{   
    for (const Triangle &tri: TriangleBuffer) {
		int minX = static_cast<int>((std::min({ 1.f, tri.a.x, tri.b.x, tri.c.x }) * WIDTH)  + 0.5f - 1.f);  // finds minx while flooring (not using floor for speed)
        int maxX = static_cast<int>((std::max({ 0.f, tri.a.x, tri.b.x, tri.c.x }) * WIDTH)  + 0.5f + 1.f);
        int minY = static_cast<int>((std::min({ 1.f, tri.a.y, tri.b.y, tri.c.y }) * HEIGHT) + 0.5f - 1.f);
        int maxY = static_cast<int>((std::max({ 0.f, tri.a.y, tri.b.y, tri.c.y }) * HEIGHT) + 0.5f + 1.f);
        if (maxX < 0 || minX >= WIDTH || maxY < 0 || minY >= HEIGHT) continue;
        
        maxX = std::min(maxX, WIDTH);
        minX = std::max(minX, 0);
        maxY = std::min(maxY, HEIGHT);
        minY = std::max(minY, 0);

		// stored precomputations

        
		// The denominator is negative when the triangle is wound clockwise, which is what we want for our coordinate system
		// make sure the alpha, beta, gamma tests are consistent with that
        float v1 = (tri.b.y - tri.c.y)
            , v2 = (tri.c.x - tri.b.x)
            , v3 = (tri.c.y - tri.a.y)
			, v4 = (tri.a.x - tri.c.x);

        float denom = v1 * v4 + v2 * (tri.a.y - tri.c.y);
        
        
		if (denom == 0.f) continue; //early outs, we only want valid triangles
        float denomInverse = 1.f / denom;
        float denomSign = std::copysignf(1.f, denom);

        for (int iy = minY; iy < maxY; iy++) {
            float y = iy * PIXEL_HEIGHT + PIXEL_MID_Y;
            for (int ix = minX; ix < maxX; ix++) {
                float x = ix * PIXEL_WIDTH + PIXEL_MID_X;
                
                float coverage = 1.f;
                float alpha = (v1 * (x - tri.c.x) + v2 * (y - tri.c.y)) * denomInverse;
                if (alpha <= 0.f) continue;
                float beta  = (v3 * (x - tri.c.x) + v4 * (y - tri.c.y)) * denomInverse;
                if (beta  <= 0.f) continue;
                float gamma = 1.f - alpha - beta; 
                if (gamma <= 0.f) continue;

                applyColor(buf[iy * WIDTH + ix], tri.col);
                
                
            }
		}
    }
}
// gets the colors for a pink sprinkle donut
RgbArray getDonutColor(Vec3 point) {
    if (point.z > 0.f) {
        return RgbArray{ 223, 140, 67, STARTING_ALPHA };
	}
    // donut frosting and sprinkles
    if (chance(rng) <= sprinklePercentage) {
        return sprinkleColors[sprinkle(rng)];
    }
    return RgbArray{ 255, 0, 255, STARTING_ALPHA };
}
// creates the unmodified and untranslated donut points 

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
// creates the donut index buffer
template<size_t nVertBig, size_t nVertSmall>
IndexBuffer<nVertBig*nVertSmall*2> generateDonutIndexBuffer()
{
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
// translates and rotates the donut points
template<size_t N>
void translateDonut(const Vec3Buffer<N> donut3dBuffer, Vec3Buffer<N>& translatedBuffer, const Vec3& center, const float thetaX=0.f, const float thetaY=0.f, const float thetaZ=0.f)
{
    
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
// applies brightness to rgb color
RgbArray applyBrightness(const RgbArray& col, float t) {
    double l = 4.f*pow(t-0.5f, 3) + 0.5f;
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
// generates a sorted 2d triangle array from the buffers
template <size_t N>
void generateTriangleBuffer(TriangleBuffer& triangleBuffer, const Vec3Buffer<N>& vec3buffer, const Vec2Buffer<N>& translatedBuffer, const IndexBuffer<2*N>& indexBuffer, const RgbBuffer<2*N>& rgbBuffer, Camera cam, const Vec3 lightSource)
{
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

        float brightness = std::max(0.0f, dot(lightVector, normal) ); // lighting (0-1)
        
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
// inform the user to resize their terminal
void informUserResize(size_t w, size_t h) {
    std::cout << "please resize your terminal to fit all the dashes, then press any button when you are ready.\n";
    for (size_t i = 0; i < w; i++) {
        std::cout << "--";
	}
    std::cin.get();
    for (size_t j = 0; j < w; j++) {
        std::cout << "\n|||";
    }
	std::cout << "\n ";
	std::cin.get();
}
// gets the camera point based on fov and resolution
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
	terminalString.resize(MAX_STR_SIZE); // preallocate enough space

    // ----- donut vars -- to change
	constexpr size_t nVertBig = 40;
    constexpr size_t nVertSmall = 20;
    constexpr size_t nPoints = nVertBig * nVertSmall;
    constexpr size_t nTriangles = nPoints * 2;

    constexpr float rbig = 0.2f;
    constexpr float rsmall = 0.1f;

    const Vec3 camPoint = getCameraPoint(FOV);

	Camera cam{ camPoint, FOV };
    Vec3 lightSource{ -1000.f, -1000.f, 1000.f };

    TriangleBuffer donutTriangleBuffer;
    donutTriangleBuffer.reserve(nPoints); // maximum number of triangles to be rendered is half the amount of triangles

    Vec3 donutCenter(0.f, 0.f, 0.62f);

    const Vec3Buffer<nPoints> donutPointBuffer = generateDonutPointBuffer<nVertBig, nVertSmall>(rbig, rsmall);
    const IndexBuffer<nTriangles>  donutIndexBuffer = generateDonutIndexBuffer<nVertBig, nVertSmall>();
    const RgbBuffer<nTriangles> donutRgbBuffer = generateDonutRgbBuffer<nVertBig, nVertSmall>(donutPointBuffer);

    Vec3Buffer<nPoints> donutTranslatedPoints;
    Vec2Buffer<nPoints> donutProjectedPoints;
	// ----- end donut vars

    // ask user to resize window
    informUserResize(WIDTH, HEIGHT);
    
    // changing variables per loop, based on dt
    timePoint timerStart = timer::now();
    timePoint timerCur = timer::now();
    duration dt = timerStart - timerCur;
    float t = 0.0f;
	
    
    std::cout << "\033[?25l"; // hide mouse
    std::cout << "\033[0m";  

    while (true) {
        // update loop variables
        t += 1.f * static_cast<float>(dt.count());
        timerCur = timer::now();
        dt = timerCur - timerStart;
        timerStart = timerCur;

        // --- looped functions
        setBufferBlack(obj);
        // move light source
        lightSource.x = 1000.f * cosf(t);
        lightSource.y = 1000.f * sinf(t);
        // move donut
        donutCenter.x = sin(t);
        donutCenter.y = cos(t);
		donutCenter.z = 1.f;
        // translate the donut point to new center and updated rotations
        translateDonut(donutPointBuffer, donutTranslatedPoints, donutCenter, t, t, t);
		// project the translated points into 2d space 
		projectDonut(donutProjectedPoints, donutTranslatedPoints, cam);
        // create a sorted array of valid triangles
        generateTriangleBuffer(donutTriangleBuffer, donutTranslatedPoints, donutProjectedPoints, donutIndexBuffer, donutRgbBuffer, cam, lightSource);
        // create pixel buffer
        generatePixelBuffer(obj, donutTriangleBuffer);
        // display into terminal
        showRGBbuffer(terminalString, obj, WIDTH, HEIGHT, MAX_STR_SIZE);

    }
}   
