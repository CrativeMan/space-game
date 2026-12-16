#ifndef GAME_H
#define GAME_H

#include "player.h"
#include "renderer.h"
#include <GLFW/glfw3.h>
#include <stdbool.h>

#define MAX_PROPS 8

typedef struct {
    GLFWwindow *window;
    Renderer params;
    World world;
    Player player;
    Model crate, monkey, ship, basic_cube;
    Prop props[MAX_PROPS];
    int prop_count, world_collider_count;
    double mouse_x, mouse_y;
    bool have_mouse;
} Game;

#endif
