#include "debug_ui.h"
#include "game.h"
#include "model.h"
#include "player.h"
#include "prop.h"
#include "renderer.h"
#include "world.h"

#include <cglm/affine-pre.h>
#include <cglm/affine.h>
#include <cglm/mat4.h>
#include <cglm/types.h>
#include <stdbool.h>

#include <GLFW/glfw3.h>

#include <stdio.h>
#include <stdlib.h>

static void compute_letterbox(int fb_w, int fb_h, int *x, int *y, int *w,
                              int *h) {
    if (fb_w == 0 || fb_h == 0)
        return;
    int view_w = fb_w, view_h = (int)((float)fb_w / ASPECT);
    if (view_h > fb_h) {
        view_h = fb_h;
        view_w = (int)((float)fb_h * ASPECT);
    }
    *w = view_w;
    *h = view_h;
    *x = (fb_w - view_w) / 2, *y = (fb_h - view_h) / 2;
}

static void on_error(int code, const char *text) {
    fprintf(stderr, "GLFW %d: %s\n", code, text);
}

static void capture_mouse(GLFWwindow *window, int capture) {
    Game *game = glfwGetWindowUserPointer(window);
    glfwSetInputMode(window, GLFW_CURSOR,
                     capture ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
    if (capture && glfwRawMouseMotionSupported())
        glfwSetInputMode(window, GLFW_RAW_MOUSE_MOTION, GLFW_TRUE);
    game->have_mouse = 0; /* avoid a view jump */
}

static void on_key(GLFWwindow *window, int key, int scancode, int action,
                   int mods) {
    (void)scancode;
    (void)mods;
    Game *game = glfwGetWindowUserPointer(window);
    if (action != GLFW_PRESS)
        return;
    if (debug_ui_wants_keyboard())
        return;
    if (key == GLFW_KEY_ESCAPE)
        capture_mouse(window, 0);
    if (key == GLFW_KEY_F1)
        game->params.ps2_mode = !game->params.ps2_mode;
    if (key == GLFW_KEY_F3)
        debug_ui_toggle();
    if (key == GLFW_KEY_SPACE && game->player.on_ground)
        player_jump(&game->player);
    if (key == GLFW_KEY_F)
        player_toggle_fly(&game->player);
}

static void on_click(GLFWwindow *window, int button, int action, int mods) {
    (void)button;
    (void)mods;
    if (debug_ui_wants_mouse())
        return;
    if (action == GLFW_PRESS &&
        glfwGetInputMode(window, GLFW_CURSOR) == GLFW_CURSOR_NORMAL)
        capture_mouse(window, 1);
}

static void on_cursor(GLFWwindow *window, double x, double y) {
    Game *game = glfwGetWindowUserPointer(window);
    if (glfwGetInputMode(window, GLFW_CURSOR) != GLFW_CURSOR_DISABLED)
        return;
    if (game->have_mouse)
        player_look(&game->player, (float)(x - game->mouse_x),
                    (float)(y - game->mouse_y));
    game->mouse_x = x;
    game->mouse_y = y;
    game->have_mouse = 1;
}

static float axis(GLFWwindow *window, int positive, int negative) {
    return (float)(glfwGetKey(window, positive) == GLFW_PRESS) -
           (float)(glfwGetKey(window, negative) == GLFW_PRESS);
}

bool game_init(Game *game) {
    glfwSetErrorCallback(on_error);
    if (!glfwInit())
        return false;

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow *window = glfwCreateWindow(1280, 960, "seedrun", NULL, NULL);
    if (!window) {
        glfwTerminate();
        return false;
    }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    glfwSetWindowUserPointer(window, game);
    glfwSetKeyCallback(window, on_key);
    glfwSetMouseButtonCallback(window, on_click);
    glfwSetCursorPosCallback(window, on_cursor);
    capture_mouse(window, 1);

    game->window = window;
    game->params = renderer_init();
    game->world = world_create();
    game->player = player_spawn(&game->world);
    game->crate = model_load("resources/test_crate.glb");
    game->monkey = model_load("resources/Untitled.glb");
    game->ship = model_load("resources/ship.glb");
    game->basic_cube = model_load("resources/basic_cube.glb");
    game->props[0] =
        prop_make(&game->crate, 0.f, -5.f, 0.0f, 0.f, 1.f, &game->world);
    game->props[1] =
        prop_make(&game->monkey, 4.f, -9.f, 1.f, 0.7f, 1.f, &game->world);
    game->props[2] =
        prop_make(&game->ship, -5.f, 5.f, 2.f, 0.4f, 1.f, &game->world);
    game->props[3] =
        prop_make(&game->basic_cube, 0.f, 0.f, 5.f, 0.f, 1.f, &game->world);
    game->prop_count = 4;
    game->world_collider_count = game->world.colliders.count;
    game->have_mouse = false;

    debug_ui_init(game->window);

    return true;
}

void game_destroy(Game *game) {
    debug_ui_shutdown();
    model_destroy(&game->crate);
    model_destroy(&game->monkey);
    model_destroy(&game->ship);
    model_destroy(&game->basic_cube);
    renderer_destroy(&game->params);
    world_destroy(&game->world);
    glfwDestroyWindow(game->window);
    glfwTerminate();
}

static void sync_prop_colliders(Game *game) {
    Colliders *set = &game->world.colliders;
    set->count = game->world_collider_count;
    for (int i = 0; i < game->prop_count; i++)
        colliders_add(set, prop_collider(&game->props[i]));
}

int main(void) {
    Game game = {0};
    if (!game_init(&game))
        return EXIT_FAILURE;

    double last = glfwGetTime();
    while (!glfwWindowShouldClose(game.window)) {
        glfwPollEvents();
        debug_ui_begin();

        double now = glfwGetTime();
        float dt = glm_min((float)(now - last), 0.05f);
        last = now;

        sync_prop_colliders(&game);
        player_move(&game.player, &game.world,
                    (PlayerInput){
                        .forward = axis(game.window, GLFW_KEY_W, GLFW_KEY_S),
                        .strafe = axis(game.window, GLFW_KEY_D, GLFW_KEY_A),
                        .sprint = glfwGetKey(game.window,
                                             GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS,
                        .dt = dt,
                        .rise = axis(game.window, GLFW_KEY_SPACE,
                                     GLFW_KEY_LEFT_CONTROL),
                    });
        player_view(&game.player, game.params.camera.view);
        glm_vec3_copy(game.player.pos, game.params.camera.pos);

        /* largest 4:3 rectangle that fits the window */
        int fb_w, fb_h;
        glfwGetFramebufferSize(game.window, &fb_w, &fb_h);
        compute_letterbox(fb_w, fb_h, &game.params.view_x, &game.params.view_y,
                          &game.params.view_w, &game.params.view_h);

        render(&game.world, &game.params, game.props, game.prop_count);

        debug_ui_draw(&game, dt);
        debug_ui_render();

        glfwSwapBuffers(game.window);
    }

    game_destroy(&game);
    return EXIT_SUCCESS;
}
