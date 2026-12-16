#include "collision.h"
#include <cglm/util.h>
#include <cglm/vec3.h>
#include <float.h>
#include <math.h>

#define EPS 0.01f

Collider collider_make(const vec3 center, const vec3 half, float yaw) {
    Collider c;
    glm_vec3_copy((float *)center, c.center);
    glm_vec3_copy((float *)half, c.half);
    c.yaw = yaw;
    c.cos_yaw = cosf(yaw);
    c.sin_yaw = sinf(yaw);
    return c;
}

static bool circle_vs_box(const Collider *c, float x, float z, float radius,
                          float push[2]) {
    float dx = x - c->center[0], dz = z - c->center[2];
    float lx = dx * c->cos_yaw - dz * c->sin_yaw;
    float lz = dx * c->sin_yaw + dz * c->cos_yaw;
    float hx = c->half[0], hz = c->half[2];

    float cx = glm_clamp(lx, -hx, hx);
    float cz = glm_clamp(lz, -hz, hz);
    float ox = lx - cx, oz = lz - cz;
    float d2 = ox * ox + oz * oz;
    if (d2 >= radius * radius)
        return false;

    float px, pz;
    if (d2 >
        1e-8f) { // Center outside the boy. Pushing along the contact normal
        float d = sqrtf(d2);
        px = ox / d * (radius - d);
        pz = oz / d * (radius - d);
    } else { // Center inside the box. Leave through nearest face
        float gap_x = hx - fabsf(lx), gap_z = hz - fabsf(lz);
        if (gap_x < gap_z) {
            px = (lx < 0 ? -1.f : 1.f) * (gap_x + radius);
            pz = 0.f;
        } else {
            px = 0.f;
            pz = (lz < 0 ? -1.f : 1.f) * (gap_z + radius);
        }
    }

    push[0] = px * c->cos_yaw + pz * c->sin_yaw;
    push[1] = -px * c->sin_yaw + pz * c->cos_yaw;

    return true;
}

static float box_top(const Collider *c) { return c->center[1] + c->half[1]; }
static float box_bottom(const Collider *c) { return c->center[1] - c->half[1]; }

bool colliders_push_out(const Colliders *set, Body *body, float step_height) {
    float feet = body->pos[1], head = feet + body->height;
    bool moved = false;

    for (int pass = 0; pass < 3; pass++) {
        bool any = false;
        for (int i = 0; i < set->count; i++) {
            const Collider *c = &set->items[i];
            bool blocks =
                box_top(c) > feet + step_height && box_bottom(c) < head;
            float push[2];
            if (blocks && circle_vs_box(c, body->pos[0], body->pos[2],
                                        body->radius, push)) {
                body->pos[0] += push[0];
                body->pos[2] += push[1];
                any = moved = true;
            }
        }
        if (!any)
            break;
    }
    return moved;
}

float colliders_floor(const Colliders *set, const Body *body,
                      float step_height) {
    float best = -FLT_MAX, feet = body->pos[1];
    for (int i = 0; i < set->count; i++) {
        const Collider *c = &set->items[i];
        float top = box_top(c), push[2];
        if (top > best && top <= feet + step_height + EPS &&
            circle_vs_box(c, body->pos[0], body->pos[2], body->radius, push))
            best = top;
    }
    return best;
}

float colliders_ceiling(const Colliders *set, const Body *body) {
    float best = FLT_MAX, head = body->pos[1] + body->height;
    for (int i = 0; i < set->count; i++) {
        const Collider *c = &set->items[i];
        float bottom = box_bottom(c), push[2];
        if (bottom < best && bottom >= head - EPS &&
            circle_vs_box(c, body->pos[0], body->pos[2], body->radius, push))
            best = bottom;
    }
    return best;
}

Collider collider_from_aabb(const Aabb *local, vec4 *transform) {
    vec3 local_center, local_half, center, half;
    glm_vec3_center((float *)local->min, (float *)local->max, local_center);
    glm_vec3_sub((float *)local->max, (float *)local->min, local_half);
    glm_vec3_scale(local_half, 0.5f, local_half);

    float scale = glm_vec3_norm(transform[0]);
    glm_mat4_mulv3(transform, local_center, 1.0f, center);
    glm_vec3_scale(local_half, scale, half);

    float yaw = atan2f(-transform[0][2], transform[0][0]);
    return collider_make(center, half, yaw);
}

bool colliders_add(Colliders *set, Collider c) {
    if (set->count >= MAX_COLLIDERS) {
        fprintf(stderr, "collision: more than %d colliders\n", MAX_COLLIDERS);
        return false;
    }
    set->items[set->count++] = c;
    return true;
}
