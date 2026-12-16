#ifndef MAIN_H
#define MAIN_H

#include "model.h"
#include "player.h"

typedef struct {
    Player player;
    double mouse_x, mouse_y;
    int have_mouse; /* mouse_x/y are valid */
    int ps2_mode;
} Game;

typedef struct {
    const Model *model;
    mat4 transform;
} Prop;

#endif
