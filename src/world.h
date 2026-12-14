#ifndef WORLD_H
#define WORLD_H

#include "gfx.h"

/* the ground is a square from -WORLD_HALF to +WORLD_HALF metres */
#define WORLD_HALF 96.0f

typedef struct {
    Mesh ground, ruins;
    GLuint dirt, concrete;
} World;

World world_create(void);
/* ground height in metres at (x, z) */
float world_height(float x, float z);
void world_draw(const World *world);
void world_destroy(World *world);

#endif
