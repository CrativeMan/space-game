#ifndef DEBUG_UI_H
#define DEBUG_UI_H

#include "game.h"
#include <stdbool.h>

void debug_ui_init(GLFWwindow *window);
void debug_ui_shutdown(void);

void debug_ui_begin(void);
void debug_ui_draw(Game *game, float dt);
void debug_ui_render(void);

bool debug_ui_wants_mouse(void);
bool debug_ui_wants_keyboard(void);

void debug_ui_toggle(void);
bool debug_ui_visible(void);

#endif
