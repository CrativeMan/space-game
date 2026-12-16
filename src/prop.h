#ifndef PROP_H
#define PROP_H

#include "model.h"
#include "world.h"
#include <cglm/cglm.h>

typedef struct {
    Model *model;
    mat4 transform;
} Prop;

Prop prop_make(Model *model, float x, float z, float height, float yaw,
               float scale, const World *world);
Collider prop_collider(const Prop *prop);

#endif
