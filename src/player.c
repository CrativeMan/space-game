#include "player.h"
#include "world.h"

#include <iso646.h>
#include <math.h>

#define EYE_HEIGHT 1.7f
#define BODY_HEIGHT 1.8f
#define BODY_RADIUS 0.4f
#define STEP_HEIGHT 0.35f

#define WALK_SPEED 4.0f
#define SPRINT_SPEED 7.5f
#define FLY_SPEED 12.f
#define FLY_SPRINT 30.f
#define SENSITIVITY 0.0022f

#define GRAVITY 9.81f
#define JUMP_HEIGHT 1.2f
#define SNAP_DISTANCE STEP_HEIGHT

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

static void walk_horizontal(Body *body, const Player *p, const World *world,
                            PlayerInput in) {
    float dx = 0.0f, dz = 0.0f;
    float len = hypotf(in.forward, in.strafe);
    if (len > 0.0f) {
        /* normalised, so diagonals are not faster */
        float speed = (in.sprint ? SPRINT_SPEED : WALK_SPEED) * in.dt / len;
        float s = sinf(p->yaw), c = cosf(p->yaw);
        dx = (in.forward * s + in.strafe * c) * speed;
        dz = (-in.forward * c + in.strafe * s) * speed;
    }

    int steps = (int)ceilf(hypotf(dx, dz) / (0.5f * BODY_RADIUS));
    if (steps < 1)
        steps = 1;
    for (int i = 0; i < steps; i++) {
        body->pos[0] += dx / (float)steps;
        body->pos[2] += dz / (float)steps;
        colliders_push_out(&world->colliders, body, STEP_HEIGHT);
    }
}

static void walk_vertical(Body *body, Player *p, const World *world, float dt) {
    float feet = body->pos[1];

    float support = world_height(world, body->pos[0], body->pos[2]);
    if (p->vel_y <= 0.0f)
        support = fmaxf(support, colliders_floor(&world->colliders, body,
                                                 STEP_HEIGHT));

    if (p->on_ground && p->vel_y <= 0.0f && feet - support <= SNAP_DISTANCE) {
        /* walking: follow the ground up and down instead of hopping */
        feet = support;
        p->vel_y = 0.0f;
    } else {
        p->vel_y -= GRAVITY * dt;
        float new_feet = feet + p->vel_y * dt;

        if (p->vel_y > 0.0f) { /* rising: hit our head on an overhang? */
            float ceiling = colliders_ceiling(&world->colliders, body);
            if (new_feet + BODY_HEIGHT > ceiling) {
                new_feet = fmaxf(ceiling - BODY_HEIGHT, feet);
                p->vel_y = 0.0f;
            }
        }

        if (new_feet <= support) { /* landed */
            new_feet = support;
            p->vel_y = 0.0f;
            p->on_ground = true;
        } else {
            p->on_ground = false;
        }
        feet = new_feet;
    }
    body->pos[1] = feet;
}

static void fly(Player *p, PlayerInput in) {
    float cp = cosf(p->pitch), sp = sinf(p->pitch);
    float s = sinf(p->yaw), c = cosf(p->yaw);
    vec3 fwd = {s * cp, sp, -c * cp};
    vec3 right = {c, 0.f, s};
    float speed = (in.sprint ? FLY_SPRINT : FLY_SPEED) * in.dt;

    p->pos[0] += (in.forward * fwd[0] + in.strafe * right[0]) * speed;
    p->pos[1] += (in.forward * fwd[1] + in.rise) * speed;
    p->pos[2] += (in.forward * fwd[2] + in.strafe * right[2]) * speed;
}

static void walk(Player *p, const World *world, PlayerInput in) {
    Body body = {
        .pos = {p->pos[0], p->pos[1] - EYE_HEIGHT, p->pos[2]},
        .radius = BODY_RADIUS,
        .height = BODY_HEIGHT,
    };

    walk_horizontal(&body, p, world, in);
    walk_vertical(&body, p, world, in.dt);

    p->pos[0] = body.pos[0];
    p->pos[1] = body.pos[1] + EYE_HEIGHT;
    p->pos[2] = body.pos[2];
}

void player_move(Player *p, const World *world, PlayerInput in) {
    if (p->flying)
        fly(p, in);
    else
        walk(p, world, in);

    float limit = WORLD_HALF - 2.0f; /* both modes stay inside the world */
    p->pos[0] = glm_clamp(p->pos[0], -limit, limit);
    p->pos[2] = glm_clamp(p->pos[2], -limit, limit);
}

void player_view(const Player *p, mat4 view) {
    vec3 eye = {p->pos[0], p->pos[1], p->pos[2]};
    vec3 dir = {sinf(p->yaw) * cosf(p->pitch), sinf(p->pitch),
                -cosf(p->yaw) * cosf(p->pitch)};
    glm_look(eye, dir, (vec3){0.0f, 1.0f, 0.0f}, view);
}
