#ifndef PLAYER_H
#define PLAYER_H

#include <cglm/cglm.h>

typedef struct {
    vec3 pos;         /* eye position */
    float yaw, pitch; /* radians */
} Player;

Player player_spawn(void);
void player_look(Player *p, float dx, float dy);
/* forward and strafe are -1..1 */
void player_move(Player *p, float forward, float strafe, int sprint, float dt);
void player_view(const Player *p, mat4 view);

#endif
