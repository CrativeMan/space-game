#include "prop.h"
#include "world.h"

Prop prop_make(Model *model, float x, float z, float height,
                      float yaw, float scale, const World *world) {
    Prop p = {.model = model};
    glm_translate_make(p.transform, (vec3){x, world_height(world, x, z) + height, z});
    glm_rotate_y(p.transform, yaw, p.transform);
    glm_scale_uni(p.transform, scale);
    return p;
}
