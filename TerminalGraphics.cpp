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
const float dx = 1.0f / WIDTH;
const float dy = 1.0f / HEIGHT;
const float cx = dx / 2;
const float cy = dy / 2;
const float maxPixelSize = 1.f / (std::max(WIDTH, HEIGHT));
const float sprinklePercentage = 0.05f;
unsigned int seed = 100;
using rgbArray = std::array<uint8_t, 4  >;
using pixelBuffer = std::array<rgbArray, WIDTH * HEIGHT>;

const std::string pixelTemplateStr = "\033[48;2;255;255;255m  ";
const std::string endlnTemplateStr = "\n";
const float pi = 3.14159f;

constexpr int numSprinkles = 6;
const std::array<rgbArray, numSprinkles> sprinkleColors = {
    rgbArray{ 6, 181, 131, 255 },
    rgbArray{ 239, 221, 0, 255 },
    rgbArray{ 249, 159, 13, 255 },
    rgbArray{ 156, 47, 188, 255 },
    rgbArray{ 227, 4, 39, 255 },
    rgbArray{ 9, 148, 227, 255 }
};

std::minstd_rand rng(seed);
std::uniform_int_distribution<int> sprinkle(0, numSprinkles-1);
std::uniform_real_distribution<float> chance(0, 1);

struct p3 {
    float x;
    float y;
    float z;
	p3() = default;
    p3(float x, float y, float z) : x(x), y(y), z(z) {};
};

struct p2 {
    float x;
    float y;
    p2() = default;
    p2(float x, float y) : x(x), y(y) {}
    p2(p3 pt) : x(pt.x), y(pt.y) {}
};

struct TriData {
    size_t p1;
    size_t p2;
    size_t p3;
	rgbArray col;
    TriData() = default;
    TriData(size_t p1, size_t p2, size_t p3, rgbArray(col)) : p1(p1), p2(p2), p3(p3), col(col) {} ;
};

struct Tri {
    p2 a;
    p2 b;
    p2 c;
    rgbArray col;
    float depth;
	Tri(p2 a, p2 b, p2 c, rgbArray col, float depth) : a(a), b(b), c(c), col(col), depth(depth) {}
    Tri(float ax, float ay, float bx, float by, float cx, float cy, rgbArray col) : a(ax, ay), b(bx, by), c(cx, cy), col(col), depth(0.f) {}
};
bool isNorm(p2 pt) {
    return !(pt.x < 0.f || pt.x > 1.f || pt.y < 0.f || pt.y > 1.f);
}
bool TriCompare(const Tri& t1, const Tri& t2) {
    return t1.depth > t2.depth; // farthest to nearest
}

rgbArray operator*(const rgbArray& lhs, float rhs) {
    return rgbArray{
    static_cast<uint8_t>(rhs * lhs[0]),
    static_cast<uint8_t>(rhs * lhs[1]),
    static_cast<uint8_t>(rhs * lhs[2]),
                               lhs[3]
    };
}
rgbArray operator*(float lhs, const rgbArray& rhs) {
    return rgbArray{
    static_cast<uint8_t>(lhs * rhs[0]),
    static_cast<uint8_t>(lhs * rhs[1]),
    static_cast<uint8_t>(lhs * rhs[2]),
                               rhs[3]
    };
}
p3 operator-(const p3& lhs, const p3& rhs) {
    return p3{ lhs.x - rhs.x, lhs.y - rhs.y, lhs.z - rhs.z };
}
p3 operator+(const p3& lhs, const p3& rhs) {
    return p3{ lhs.x + rhs.x, lhs.y + rhs.y, lhs.z + rhs.z };
}
p3 operator*(const p3& lhs, float rhs) {
    return p3{ lhs.x * rhs, lhs.y * rhs , lhs.z * rhs };
}
p3 operator*(float lhs, const p3& rhs) {
    return p3{ lhs * rhs.x, lhs * rhs.y , lhs * rhs.z };
}

p2 operator+(const p2& lhs, const p2& rhs) {
    return p2{ lhs.x + rhs.x, lhs.y + rhs.y};
}
p2 operator-(const p2& lhs, const p2& rhs) {
    return p2{ lhs.x - rhs.x, lhs.y - rhs.y };
}
p2 operator*(const p2& lhs, float rhs) {
    return p2{ lhs.x * rhs, lhs.y * rhs};
}
p2 operator*(float lhs, const p2& rhs) {
    return p2{ lhs * rhs.x, lhs * rhs.y };
}

float sgnArea(const p2& a, const p2& b) {
	return a.x * b.y - a.y * b.x;
}
p3 cross(const p3& a, const p3& b) {
    return p3{
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x
    };
}
float dot(const p2& a, const p2& b) {
    return a.x * b.x + a.y * b.y;
}
float dot(const p3& a, const p3& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

p3 normalize(p3 obj) {
    return 1.f/sqrtf(dot(obj, obj)) * obj;
}
p2 normalize(p2 obj) {
    return 1.f/sqrtf(dot(obj, obj)) * obj;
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

void setBufferBlack(pixelBuffer& buf) {
    for (auto& p : buf) {
        p = { 0, 0, 0, 0 }; 
    }
}

template <typename Func>
void makeBuffer(pixelBuffer& buf, size_t w, size_t h, Func func)
{
    const float dx = 1.0f / (w - 1);
    const float dy = 1.0f / (h - 1);

    size_t idx = 0;

    for (size_t iy = 0; iy < h; iy++) {
        float y = iy * dy;
        for (size_t ix = 0; ix < w; ix++) {
            float x = ix * dx;
            func(buf[idx], x, y);
            idx++;
        }
    }
}
void combineColors(rgbArray& dest, const rgbArray& src) {
    // simple alpha blending assuming src alpha is in src[3]
    float alpha = src[3] / 255.0f;
    for (size_t i = 0; i < 3; i++) {
        dest[i] = static_cast<uint8_t>(dest[i] * (1 - alpha) + src[i] * alpha);
    }

}
void triShader(rgbArray& c, float px, float py, const Tri& tri, const float aa = 1.f) {
    float denom = (tri.b.y - tri.c.y) * (tri.a.x - tri.c.x) + (tri.c.x - tri.b.x) * (tri.a.y - tri.c.y);
	bool pos = denom > 0;
    if (denom == 0) return; // degenerate triangle
    float alpha = (tri.b.y - tri.c.y) * (px - tri.c.x) + (tri.c.x - tri.b.x) * (py - tri.c.y);
    if (alpha < 0 && pos) return;
    float beta = (tri.c.y - tri.a.y) * (px - tri.c.x) + (tri.a.x - tri.c.x) * (py - tri.c.y);
    if (beta < 0 && pos) return;
    // 1 < gamma + beta + alpha
    if (beta + alpha > denom && pos) return;

    float w = std::min(std::abs(alpha), std::min(std::abs(beta), std::abs(denom - beta - alpha)));
    float coverage = std::clamp((w + maxPixelSize) / maxPixelSize, 0.f, 1.f);
    c[3] = static_cast<uint8_t>(c[3] * coverage);
   // controls AA thickness
    combineColors(c, tri.col);

}
void makeTriArrayTest(std::vector<Tri>& triarr) {
    int numTris = 600;
    float r = 0.2f;
	float dtheta = 2 * pi / numTris;
    std::array<rgbArray, 5> col = {
        rgbArray{ 255, 255, 120  , 255 },
        rgbArray{ 255, 255, 0  , 255 },
        rgbArray{ 255, 0  , 255, 255 },
        rgbArray{ 0  , 255, 0  , 255 },
        rgbArray{ 0  , 0  , 255, 255 }
    };
    for (int i = 0; i < numTris; i++) {
        float x = r * cosf(dtheta * i) + 0.5f;
        float y = r * sinf(dtheta * i) + 0.5f;
		float x2 = r * cosf(dtheta * (i + 1)) + 0.5f;
        float y2 = r * sinf(dtheta * (i + 1)) + 0.5f;
        triarr.push_back(Tri(0.5f, 0.5f, x, y, x2, y2, col[i % col.size()]));
	}
    
}

void applyTriShader(pixelBuffer& buf, std::vector<Tri>& triarr)
{   
    size_t idx = 0;
    for (Tri &tri : triarr) {
        // bounding box 
		int minX = static_cast<int>(          ( std::min({ tri.a.x, tri.b.x, tri.c.x }) * WIDTH) );  // finds minx while flooring (not using floor for speed)
        int maxX = static_cast<int>(std::ceil ( std::max({ tri.a.x, tri.b.x, tri.c.x }) * WIDTH) );
        int minY = static_cast<int>(          ( std::min({ tri.a.y, tri.b.y, tri.c.y }) * HEIGHT) );
        int maxY = static_cast<int>(std::ceil ( std::max({ tri.a.y, tri.b.y, tri.c.y }) * HEIGHT) );

        if (maxX < 0 || minX >= WIDTH || maxY < 0 || minY >= HEIGHT) continue;
        
        for (int iy = minY; iy < maxY; iy++) {
            float y = iy * dy + cy;
            for (int ix = minX; ix < maxX; ix++) {
                float x = ix * dx + cx;
				if (x < 0.f || x > 1.f || y < 0.f || y > 1.f) continue;
                triShader(buf[iy * WIDTH + ix], x, y, tri);
            }
		}
    }
}

void coolShader(rgbArray& p, float x, float y) { // default shader for testing
    if (x == 0.f || x == 1.f || y == 0.f || y == 1.f) { p = { 255 , 255 , 255 }; return; }
    
    uint8_t r = static_cast<uint8_t>(x * 255);
    uint8_t g = static_cast<uint8_t>(y * 255);
    uint8_t b = 128;
    uint8_t a = 100;
    p = { r , g , b };
}

rgbArray getDonutColor(p3 point) {
    if (point.z > 0.f) {
        return rgbArray{ 223, 140, 67, 255 };
	}
    // donut frosting and sprinkles
    if (chance(rng) <= sprinklePercentage) {
        return sprinkleColors[sprinkle(rng)];
    }
    return rgbArray{ 255, 0, 255, 255 };
}

void generateDonutVars(p3 standingContainer[], 
                       TriData triData[],
                       float bigR, float smallR, size_t nVertBig, size_t nVertSmall) {
    // this will be a constant, non-changing list used all frames
    float dthetaBig = 2 * pi / nVertBig;
    float dthetaSmall = 2 * pi / nVertSmall;

    for (size_t i = 0; i < nVertBig; i++)
    {
        for (size_t j = 0; j < nVertSmall; j++)
        {
            p3 v;
            // storing 
            float cosB = cosf(dthetaBig * i);
            float sinB = sinf(dthetaBig * i);
            float cosS = cosf(dthetaSmall * j);
            float sinS = sinf(dthetaSmall * j);

            // using spherical coordinates
            v.x = bigR * cosB + smallR * cosB * cosS;
            v.y = bigR * sinB + smallR * sinB * cosS;
            v.z = smallR * sinS;
            standingContainer[i * nVertSmall + j] = v;
            // the way the vertices are setup you must loop through all the small ring before you go once through the big one

			// create indices for triangles
            size_t tl = i * nVertSmall + j;
            size_t tr = ((i + 1) % nVertBig) * nVertSmall + j;
            size_t bl = i * nVertSmall + (j + 1) % nVertSmall;
            size_t br = ((i + 1) % nVertBig) * nVertSmall + (j + 1) % nVertSmall;


            // clockwise winding
            triData[(i * nVertSmall + j) * 2] = TriData(tl, tr, bl, getDonutColor(v)); 
            triData[(i * nVertSmall + j) * 2 + 1] = TriData(tr, br, bl, getDonutColor(v));

        }
    }
}

void transformDonutVectors(const p3 standingContainerp3[], p3 changingContainerp3[], p2 changingContainerp2[], size_t size,
                           const p3& center, const p3& campos, const float& fov,
                           const float thetax=0.f, const float thetay=0.f, const float thetaz=0.f)
{
    // this will be applied to the unchanged list
    for (size_t i = 0; i < size; i++) {
        const p3 &p = standingContainerp3[i];
        p3 v = p;
        if (thetax != 0.f || thetay != 0.f || thetaz != 0.f) {

            float  otv = v.y; // old temperary value

            // about x
            v.y = v.y * cosf(thetax) - v.z * sinf(thetax);
            v.z = otv * sinf(thetax) + v.z * cosf(thetax);

            // about y
            otv = v.x;
            v.x = v.x * cosf(thetay) + v.z * sinf(thetay);
            v.z = -otv * sinf(thetay) + v.z * cosf(thetay);

            // about z 
            otv = v.x;
            v.x = v.x * cosf(thetaz) - v.y * sinf(thetaz);
            v.y = otv * sinf(thetaz) + v.y * cosf(thetaz);

            v.x += center.x;
            v.y += center.y;
            v.z += center.z;

        }
		// project to 2D
        float dz = campos.z - v.z;
        if (dz == 0) dz = 0.001f; // invalid z value
        float ratio = campos.z / dz;
        p2 dp((campos.x - v.x) * ratio + 0.5f, (campos.y - v.y) * ratio + 0.5f); // centered
        changingContainerp2[i] = dp;
        changingContainerp3[i] = v;
    }
}

void getValidTriangles(std::vector<Tri>& triarr,
                       const p2 changingContainerp2[], const p3 changingContainerp3[],
                       const TriData triData[], size_t size, const p3& campos, const p3& lightSource)
{
    triarr.clear();
    for (size_t i = 0; i < size*2; i++){
		p2 triPt1 = changingContainerp2[triData[i].p1];
		p2 triPt2 = changingContainerp2[triData[i].p2];
        p2 triPt3 = changingContainerp2[triData[i].p3];
        if (!(isNorm(triPt1) || isNorm(triPt2) || isNorm(triPt3))) continue; // early out
        p3 tri3dPt1 = changingContainerp3[triData[i].p1];
        p3 tri3dPt2 = changingContainerp3[triData[i].p2];
        p3 tri3dPt3 = changingContainerp3[triData[i].p3];
        if (tri3dPt1.z < 0 || tri3dPt2.z < 0 || tri3dPt3.z < 0) continue;
		p3 midpoint3d = (tri3dPt1 + tri3dPt2 + tri3dPt3) * (1.f / 3.f);
        //float depth = changingContainerp3[triBuffer[i].p1].z + changingContainerp3[triBuffer[i].p2].z + changingContainerp3[triBuffer[i].p3].z;
        float depth = midpoint3d.z;
		p3 camVector = midpoint3d - campos;
        p3 normal = normalize(cross(tri3dPt3 - tri3dPt1, tri3dPt2 - tri3dPt1));
		if (dot(normal, camVector) < 0) continue; // backface culling
        p3 lightVector = normalize(lightSource - midpoint3d);
        float brightness = std::max(0.1f, dot(lightVector, normal));
		triarr.push_back(Tri(triPt1, triPt2, triPt3, triData[i].col * brightness, depth));
    }
    std::sort(triarr.begin(), triarr.end(), TriCompare);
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
p3 getCamPoint(float fov, float resx=1.f) {
    if (fov == 0) {
		// orthographic projection
        return p3{ 0.f, 0.f, -10000.f };
    }
    float fovRad = fov * (pi / 180.f);
    float z = resx / tanf(fovRad / 2);
    return p3{0.f, 0.f, -z};
}
int main()
{   
    pixelBuffer obj;
    setBufferBlack(obj);
    std::string terminalString;
    const size_t max_str_size = WIDTH * HEIGHT * pixelTemplateStr.size() + HEIGHT * endlnTemplateStr.size();
	terminalString.resize(max_str_size); // preallocate enough space
    const int fps = 60;
    // ----- donut vars
	constexpr size_t nVertBig = 200;
    constexpr size_t nVertSmall = 73;
    constexpr size_t nPts = nVertBig * nVertSmall;
	
	const int fov = 100;
    const p3 camPoint = getCamPoint(fov);

	p3 center{ 0.1, 0, 0.62f };
    p3 lightSource{ -1000.f, -1000.f, 1000.f };

    float rbig = 0.2f;
    float rsmall = 0.1f;
    p3 standingPoints3d[nPts];
    p3 changingPoints3d[nPts];
    p2 points2d[nPts];

    TriData triBuffer[nPts * 2];
    std::vector<Tri> triarr;
    triarr.reserve(nPts); // maximum number of triangles to be rendered

	generateDonutVars(standingPoints3d, triBuffer, rbig, rsmall, nVertBig, nVertSmall);
	// ----- end donut vars
    informUserResize(WIDTH, HEIGHT);
    float t = 0.0f;
	double dt = 0.0f;
    auto lastTime = std::chrono::high_resolution_clock::now();
    //std::vector<Tri> triarr;
	//makeTriArrayTest(triarr);
	// create a triangle for testing
    std::cout << "\033[?25l"; // hide mouse
    std::cout << "\033[0m";  
    size_t maxval = 0;
    while (true) {
        t += 0.05f;
        setBufferBlack(obj);
        applyTriShader(obj, triarr);
        buildRGB(terminalString, obj, WIDTH, HEIGHT);
        transformDonutVectors(standingPoints3d, changingPoints3d, points2d, nPts, center, camPoint, fov, t, t, t);
        getValidTriangles(triarr, points2d, changingPoints3d, triBuffer, nPts, camPoint, lightSource);
		center.x = cosf(t * 0.5f);
		center.y = sinf(t * 0.5f);
		center.z = 3.f + 3 * sinf(t);
        std::cout << "\033[H";
		std::cout << std::flush << terminalString;

    }

    std::cout << "\033[ ?25h";   // show cursor
    std::cout << "\033[?1049l"; // restore buffer
}   
