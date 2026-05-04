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

    const float FOV = 12;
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
    if (argc <= 1 || std::string(argv[1]) != "-t"){
        informUserResize(WIDTH, HEIGHT);
    }
    
    // changing variables per loop, based on dt
    timePoint timerStart = timer::now();
    timePoint timerCur = timer::now();
    duration dt = timerStart - timerCur;
    float t = 0.0f;
	
    double twopi = 3.141592 * 2.0;
    startTerminal();
    while (t < twopi) {
        // update loop variables
        /*
        t += 1.f * static_cast<float>(dt.count());
        timerCur = timer::now();
        dt = timerCur - timerStart;
        timerStart = timerCur;
        */
        t += 0.01f;
        // --- looped functions:
        setBufferBlack(obj);
        // move light source
        lightSource.x = 10.f * cosf(t);
        lightSource.y = 10.f * sinf(t);
        // move donut
        donutCenter.x = sin(t)/2;
        donutCenter.y = cos(t)/2;
		donutCenter.z = 0.5f;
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
    endTerminal();
}   
