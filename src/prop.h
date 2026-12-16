#ifndef PROP_H
#define PROP_H

#include "model.h"
#include <cglm/cglm.h>

typedef struct {
    const Model *model;
    mat4 transform;
} Prop;

Prop prop_make(const Model *model, float x, float z, float height, float yaw,
               float scale);

#endif
