#include "controls.hpp"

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
Vec3 getCameraPoint(float fov, float resx) {
    if (fov == 0) {
		// orthographic projection
        return Vec3{ 0.f, 0.f, -10000.f };
    }
    float fovRad = fov * (3.14159f / 180.f);
    float z = resx / tanf(fovRad / 2);
    return Vec3{0.f, 0.f, -z};
}
