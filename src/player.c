#include "player.h"
#include "world.h"

#include <iso646.h>
#include <math.h>

#define EYE_HEIGHT 1.7f
#define WALK_SPEED 4.0f
#define SPRINT_SPEED 7.5f
#define FLY_SPEED 12.f
#define FLY_SPRINT 30.f
#define SENSITIVITY 0.0022f
#define GRAVITY 9.81f
#define SNAP_DISTANCE 0.3f

Player player_spawn(const World *world) {
    return (Player){
        .pos = {0.0f, world_height(world, 0.0f, 0.0f) + EYE_HEIGHT,
                0.0f},
        .flying = false,
    };
}

void player_look(Player *p, float dx, float dy) {
    p->yaw += dx * SENSITIVITY;
    p->pitch =
        glm_clamp(p->pitch - dy * SENSITIVITY, glm_rad(-85.0f), glm_rad(85.0f));
}

#define JUMP_HEIGHT 1.2f /* metres */

void player_jump(Player *p) {
    if (p->flying || !p->on_ground)
        return;
    p->on_ground = 0;
    p->vel_y = sqrtf(2.f * GRAVITY * JUMP_HEIGHT); /* about 4.85 m/s */
}

void player_toggle_fly(Player *p) {
    if (!p->flying) {
        p->vel_y = 0;
        p->on_ground = false;
    }
    p->flying = !p->flying;
}

void player_move(Player *p, const World *world, PlayerInput input) {
    printf("dt=%f fwd=%f y=%f\n", input.dt, input.forward, p->pos[1]);
    // jumping/flying
    if (!p->flying) {
        float len = hypotf(input.forward, input.strafe);
        if (len > 0.0f) {
            /* normalised, so diagonals are not faster */
            float step = (input.sprint ? SPRINT_SPEED : WALK_SPEED) * input.dt / len;
            float s = sinf(p->yaw), c = cosf(p->yaw);
            p->pos[0] += (input.forward * s + input.strafe * c) * step;
            p->pos[2] += (-input.forward * c + input.strafe * s) * step;
        }
        float limit = WORLD_HALF - 2.0f;
        p->pos[0] = glm_clamp(p->pos[0], -limit, limit);
        p->pos[2] = glm_clamp(p->pos[2], -limit, limit);
        float floor_y = world_height(world, p->pos[0], p->pos[2]) + EYE_HEIGHT;
        int snap = p->on_ground && p->vel_y <= 0.0f &&
                   p->pos[1] - floor_y <= SNAP_DISTANCE;

        if (snap) {
            p->pos[1] = floor_y;
            p->vel_y = 0.f;
            p->on_ground = 1;
        } else {
            p->vel_y -= GRAVITY * input.dt;
            p->pos[1] += p->vel_y * input.dt;

            if (p->pos[1] <= floor_y) {
                p->pos[1] = floor_y;
                p->vel_y = 0.f;
                p->on_ground = 1;
            } else {
                p->on_ground = 0;
            }
        }
    } else {
        float cp = cosf(p->pitch), sp = sinf(p->pitch);
        float s = sinf(p->yaw), c = cosf(p->yaw);
        vec3 fwd = {s * cp, sp, -c * cp};
        vec3 right = {c, 0.f, s};
        float speed = input.sprint ? FLY_SPRINT : FLY_SPEED;

        p->pos[0] += (input.forward * fwd[0] + input.strafe * right[0]) * speed * input.dt;
        p->pos[1] += (input.forward * fwd[1] + input.rise) * speed * input.dt;
        p->pos[2] += (input.forward * fwd[2] + input.strafe * right[2]) * speed * input.dt;
    }
}

void player_view(const Player *p, mat4 view) {
    vec3 eye = {p->pos[0], p->pos[1], p->pos[2]};
    vec3 dir = {sinf(p->yaw) * cosf(p->pitch), sinf(p->pitch),
                -cosf(p->yaw) * cosf(p->pitch)};
    glm_look(eye, dir, (vec3){0.0f, 1.0f, 0.0f}, view);
}
