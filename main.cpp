#include "vector.hpp"
#include "rgb.hpp"
#include "triangle.hpp"
#include "controls.hpp"
#include "donut.hpp"

int main(int argc, char* argv[])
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

    const float FOV = 90;
    const Vec3 camPoint = getCameraPoint(FOV, 1.0f);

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
        /*
        t += 1.f * static_cast<float>(dt.count());
        timerCur = timer::now();
        dt = timerCur - timerStart;
        timerStart = timerCur;
        */
        t += 0.001f;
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
