#include "player.h"
#include "world.h"

#include <iso646.h>
#include <math.h>

#define EYE_HEIGHT 1.7f
#define WALK_SPEED 4.0f
#define SPRINT_SPEED 7.5f
#define SENSITIVITY 0.0022f
#define GRAVITY 9.81f
#define SNAP_DISTANCE 0.3f

Player player_spawn(const World *world) {
    return (Player){
        .pos = {0.0f, world_height(world, 0.0f, 0.0f) + EYE_HEIGHT + 10.f, 0.0f}};
}

void player_look(Player *p, float dx, float dy) {
    p->yaw += dx * SENSITIVITY;
    p->pitch =
        glm_clamp(p->pitch - dy * SENSITIVITY, glm_rad(-85.0f), glm_rad(85.0f));
}

#define JUMP_HEIGHT 1.2f   /* metres */

void player_jump(Player *p) {
    if (!p->on_ground) return;
    p->on_ground = 0;
    p->vel_y = sqrtf(2.f * GRAVITY * JUMP_HEIGHT);   /* about 4.85 m/s */
}

void player_move(Player *p, const World *world, float forward, float strafe, int sprint, float dt) {
    float len = hypotf(forward, strafe);
    if (len > 0.0f) {
        /* normalised, so diagonals are not faster */
        float step = (sprint ? SPRINT_SPEED : WALK_SPEED) * dt / len;
        float s = sinf(p->yaw), c = cosf(p->yaw);
        p->pos[0] += (forward * s + strafe * c) * step;
        p->pos[2] += (-forward * c + strafe * s) * step;
    }
    float limit = WORLD_HALF - 2.0f;
    p->pos[0] = glm_clamp(p->pos[0], -limit, limit);
    p->pos[2] = glm_clamp(p->pos[2], -limit, limit);

    // jumping/flying
    float floor_y = world_height(world, p->pos[0], p->pos[2]) + EYE_HEIGHT;
    int snap = p->on_ground && p->vel_y <= 0.0f &&
               p->pos[1] - floor_y <= SNAP_DISTANCE;

    if (snap) {
        p->pos[1] = floor_y;
        p->vel_y = 0.f;
        p->on_ground = 1;
    } else {
        p->vel_y -= GRAVITY * dt;
        p->pos[1] += p->vel_y * dt;

        if (p->pos[1] <= floor_y) {
            p->pos[1] = floor_y;
            p->vel_y = 0.f;
            p->on_ground = 1;
        } else {
            p->on_ground = 0;
        }
    }
}

void player_view(const Player *p, mat4 view) {
    vec3 eye = {p->pos[0], p->pos[1], p->pos[2]};
    vec3 dir = {sinf(p->yaw) * cosf(p->pitch), sinf(p->pitch),
                -cosf(p->yaw) * cosf(p->pitch)};
    glm_look(eye, dir, (vec3){0.0f, 1.0f, 0.0f}, view);
}
