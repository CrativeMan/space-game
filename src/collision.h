#ifndef COLLISION_H
#define COLLISION_H

#include <cglm/cglm.h>
#include <cglm/types.h>
#include <stdbool.h>

#define MAX_COLLIDERS 256

typedef struct {
    vec3 min, max;
} Aabb;

typedef struct {
    vec3 center;
    vec3 half;
    float yaw;
    float cos_yaw, sin_yaw;
} Collider;

typedef struct {
    Collider items[MAX_COLLIDERS];
    int count;
} Colliders;

typedef struct {
    vec3 pos;
    float radius;
    float height;
} Body;

Collider collider_make(const vec3 center, const vec3 half, float yaw);
Collider collider_from_aabb(const Aabb *local, mat4 transform);
bool colliders_add(Colliders *set, Collider c);

bool colliders_push_out(const Colliders *set, Body *body, float step_height);
float colliders_floor(const Colliders *set, const Body *body, float step_height);
float colliders_ceiling(const Colliders *set, const Body *body);

#endif
