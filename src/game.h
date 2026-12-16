#ifndef MAIN_H
#define MAIN_H

#include "player.h"

typedef struct {
    Player player;
    double mouse_x, mouse_y;
    int have_mouse; /* mouse_x/y are valid */
    int ps2_mode;
} Game;

#endif
