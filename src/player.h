#ifndef PLAYER_H
#define PLAYER_H

#include <cglm/cglm.h>

#define JUMP_SPEED 20.f

typedef struct {
    vec3 pos;         /* eye position */
    float yaw, pitch; /* radians */
    float vel_y;
    int on_ground;
} Player;

Player player_spawn(void);
void player_look(Player *p, float dx, float dy);
/* forward and strafe are -1..1 */
void player_move(Player *p, float forward, float strafe, int sprint, float dt);
void player_view(const Player *p, mat4 view);

#endif
