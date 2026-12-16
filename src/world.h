#ifndef WORLD_H
#define WORLD_H

#include "collision.h"
#include "gfx.h"

#define WORLD_HALF 96.0f
#define CELLS 128

typedef struct {
    Mesh ground, ruins;
    GLuint dirt, concrete;
    float heights[CELLS + 1][CELLS + 1];
    Colliders colliders;
} World;

World world_create(void);
/* ground height in metres at (x, z) */
float world_height(const World *world, float x, float z);
void world_draw(const World *world);
void world_destroy(World *world);

#endif
