#ifndef PLAYER_H
#define PLAYER_H

#include "world.h"
#include <cglm/cglm.h>
#include <stdbool.h>

typedef struct {
    float forward, strafe, rise, dt;
    int sprint;
} PlayerInput;

typedef struct {
    vec3 pos;         /* eye position */
    float yaw, pitch; /* radians */
    float vel_y;
    bool on_ground, flying;
} Player;

Player player_spawn(const World *world);
void player_look(Player *p, float dx, float dy);
void player_jump(Player *p);
void player_toggle_fly(Player *p);
void player_move(Player *p, const World *world, PlayerInput input);
void player_view(const Player *p, mat4 view);

#endif
