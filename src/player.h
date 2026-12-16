#ifndef PLAYER_H
#define PLAYER_H

#include "world.h"
#include <cglm/cglm.h>

typedef struct {
    vec3 pos;         /* eye position */
    float yaw, pitch; /* radians */
    float vel_y;
    int on_ground;
} Player;

Player player_spawn(const World *world);
void player_look(Player *p, float dx, float dy);
void player_jump(Player *p);
void player_move(Player *p, const World *world, float forward, float strafe, int sprint, float dt);
void player_view(const Player *p, mat4 view);

#endif
