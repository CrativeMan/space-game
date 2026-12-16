#include "prop.h"
#include "collision.h"
#include "world.h"
#include <cglm/mat4.h>

Prop prop_make(Model *model, float x, float z, float height,
                      float yaw, float scale, const World *world) {
    Prop p = {.model = model};
    glm_translate_make(p.transform, (vec3){x, world_height(world, x, z) + height, z});
    glm_rotate_y(p.transform, yaw, p.transform);
    glm_scale_uni(p.transform, scale);
    return p;
}

Collider prop_collider(const Prop *prop) {
    mat4 m;
    glm_mat4_copy((vec4 *)prop->transform, m);
    return collider_from_aabb(&prop->model->bounds, m);
}
