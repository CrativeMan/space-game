#include "world.h"
#include "renderer.h"
#include "game.h"

#include <cglm/affine-pre.h>
#include <cglm/affine.h>
#include <cglm/mat4.h>
#include <cglm/types.h>

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <stdio.h>
#include <stdlib.h>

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
    if (key == GLFW_KEY_ESCAPE)
        capture_mouse(window, 0);
    if (key == GLFW_KEY_F1)
        game->ps2_mode = !game->ps2_mode;
    if (key == GLFW_KEY_SPACE && game->player.on_ground) {
        game->player.on_ground = 0;
        game->player.vel_y = JUMP_SPEED;
    }
}

static void on_click(GLFWwindow *window, int button, int action, int mods) {
    (void)button;
    (void)mods;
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


int main(void) {
    glfwSetErrorCallback(on_error);
    if (!glfwInit())
        return EXIT_FAILURE;

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow *window = glfwCreateWindow(1280, 960, "seedrun", NULL, NULL);
    if (!window) {
        glfwTerminate();
        return EXIT_FAILURE;
    }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    Game game = {.ps2_mode = 1};
    glfwSetWindowUserPointer(window, &game);
    glfwSetKeyCallback(window, on_key);
    glfwSetMouseButtonCallback(window, on_click);
    glfwSetCursorPosCallback(window, on_cursor);
    capture_mouse(window, 1);

    World world = world_create();
    Model crate = model_load("resources/test_crate.glb");
    Model monkey = model_load("resources/Untitled.glb");
    Model ship = model_load("resources/ship.glb");

    Prop props[] = {
        prop_make(&crate, 0.f, -5.f, 0.0f, 0.f, 1.f),
        prop_make(&monkey, 4.f, -9.f, 1.f, 0.7f, 1.f),
        prop_make(&ship, -5.f, 5.f, 2.f, 0.4f, 1.f),
    };
    const int prop_count = sizeof props / sizeof props[0];

    game.player = player_spawn();

    RenderParams params = renderer_init();

    double last = glfwGetTime();
    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();

        double now = glfwGetTime();
        float dt = glm_min((float)(now - last), 0.05f);
        last = now;
        player_move(&game.player, axis(window, GLFW_KEY_W, GLFW_KEY_S),
                    axis(window, GLFW_KEY_D, GLFW_KEY_A),
                    glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS, dt);
        player_view(&game.player, params.camera.view);

        render(window, &world, &params, props, prop_count);
    }

    model_destroy(&crate);
    model_destroy(&monkey);
    model_destroy(&ship);
    renderer_destroy(&params);
    world_destroy(&world);
    glfwDestroyWindow(window);
    glfwTerminate();
    return EXIT_SUCCESS;
}
