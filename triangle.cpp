#include "triangle.hpp"

bool compareTriangles(const Triangle& t1, const Triangle& t2) {
    return t1.depth > t2.depth; // farthest to nearest
}
void generatePixelBuffer(PixelBuffer& buf, TriangleBuffer& TriangleBuffer) {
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






