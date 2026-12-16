#ifndef MODEL_H
#define MODEL_H

#include "collision.h"
#include "gfx.h"

typedef struct {
    Mesh mesh;
    GLuint texture;
} ModelPart;

typedef struct {
    ModelPart *parts;
    int part_count;
    GLuint *textures;
    int texture_count;
    Aabb bounds;
} Model;

Model model_load(const char *path);
void model_draw(const Model *model);
void model_destroy(Model *model);

#endif
