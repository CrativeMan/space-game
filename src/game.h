#ifndef GAME_H
#define GAME_H

#include "player.h"
#include "renderer.h"
#include <GLFW/glfw3.h>

typedef struct {
    GLFWwindow *window;
    RenderParams params;
    World world;
    Player player;
    Model crate, monkey, ship;
    Prop props[8];
    int prop_count;
    double mouse_x, mouse_y;
    bool have_mouse;
} Game;

#endif
