#ifndef MATH_HELPERS_H
#define MATH_HELPERS_H

#include <cglm/cglm.h>

static inline float hash(int x, int y) {
    unsigned h = (unsigned)x * 374761393u + (unsigned)y * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return (float)((h ^ (h >> 16)) & 0xffffu) / 65535.0f;
}

/* value noise in 0..1; period > 0 makes it tile */
static inline float noise(float x, float y, int period) {
    int xi = (int)floorf(x), yi = (int)floorf(y);
    float fx = x - (float)xi, fy = y - (float)yi;
    int x1 = xi + 1, y1 = yi + 1;
    if (period > 0) {
        xi %= period;
        yi %= period;
        x1 %= period;
        y1 %= period;
    }
    fx = fx * fx * (3.0f - 2.0f * fx);
    fy = fy * fy * (3.0f - 2.0f * fy);
    return glm_lerp(glm_lerp(hash(xi, yi), hash(x1, yi), fx),
                    glm_lerp(hash(xi, y1), hash(x1, y1), fx), fy);
}
#endif
