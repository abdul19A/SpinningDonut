#include "donut.hpp"

const size_t seed = 67;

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

