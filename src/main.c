#include "gfx.h"
#include "model.h"
#include "player.h"
#include "world.h"
#include <cglm/affine-pre.h>
#include <cglm/affine.h>
#include <cglm/mat4.h>
#include <cglm/types.h>

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <stdio.h>
#include <stdlib.h>

/* PS2 NTSC-ish frame, shown on a 4:3 screen (so the pixels are not square) */
#define PS2_WIDTH 640
#define PS2_HEIGHT 448
#define ASPECT (4.0f / 3.0f)

typedef struct {
    RenderTarget *target;
    int view_x, view_y, view_w, view_h;
    GLuint world_shader, screen_shader;
    GLint u_view_proj, u_camera, u_fog, u_dither, u_model;
    GLuint empty_vao;
} RenderParams;

typedef struct {
    const Model *model;
    mat4 transform;
} Prop;

static Prop prop_make(const Model *model, float x, float z, float height,
                      float yaw, float scale) {
    Prop p = {.model = model};
    glm_translate_make(p.transform, (vec3){x, world_height(x, z) + height, z});
    glm_rotate_y(p.transform, yaw, p.transform);
    glm_scale_uni(p.transform, scale);
    return p;
}

/* every channel is a multiple of 1/31 so the sky survives 15-bit dithering */
static const float FOG[3] = {21 / 31.0f, 15 / 31.0f, 10 / 31.0f};

typedef struct {
    Player player;
    double mouse_x, mouse_y;
    int have_mouse; /* mouse_x/y are valid */
    int ps2_mode;
} Game;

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

void compute_letterbox(int fb_w, int fb_h, int *x, int *y, int *w, int *h) {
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

void render_world_pass(Game *game, World *world, RenderParams *params,
                       Prop *props, int prop_count) {
    mat4 identity = GLM_MAT4_IDENTITY_INIT;

    if (game->ps2_mode) {
        glBindFramebuffer(GL_FRAMEBUFFER, params->target->fbo);
        glViewport(0, 0, params->target->width, params->target->height);
    } else {
        glViewport(params->view_x, params->view_y, params->view_w,
                   params->view_h);
    }
    glEnable(GL_SCISSOR_TEST); /* so the clear leaves the bars black */
    if (game->ps2_mode)
        glScissor(0, 0, params->target->width, params->target->height);
    else
        glScissor(params->view_x, params->view_y, params->view_w,
                  params->view_h);
    glClearColor(FOG[0], FOG[1], FOG[2], 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glDisable(GL_SCISSOR_TEST);

    mat4 view, proj, view_proj;
    player_view(&game->player, view);
    glm_perspective(glm_rad(60.0f), ASPECT, 0.1f, 200.0f, proj);
    glm_mat4_mul(proj, view, view_proj);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glUseProgram(params->world_shader);
    glUniformMatrix4fv(params->u_view_proj, 1, GL_FALSE,
                       (const float *)view_proj);
    glUniform3fv(params->u_camera, 1, game->player.pos);
    glUniform3fv(params->u_fog, 1, FOG);
    glUniform1i(params->u_dither, game->ps2_mode);
    glUniformMatrix4fv(params->u_model, 1, GL_FALSE, (const float *)identity);
    world_draw(world);
    for (int i = 0; i < prop_count; i++) {
        glUniformMatrix4fv(params->u_model, 1, GL_FALSE,
                           (const float *)props[i].transform);
        model_draw(props[i].model);
    }
}

void render_screen_pass(Game *game, RenderParams *params) {
    if (game->ps2_mode) {
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glViewport(params->view_x, params->view_y, params->view_w,
                   params->view_h);
        glDisable(GL_DEPTH_TEST);
        glDisable(GL_CULL_FACE);
        glUseProgram(params->screen_shader);
        glBindTexture(GL_TEXTURE_2D, params->target->color);
        glBindVertexArray(params->empty_vao);
        glDrawArrays(GL_TRIANGLES, 0, 3);
    }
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

    GLuint world_shader =
        shader_load("shaders/world.vert", "shaders/world.frag");
    GLuint screen_shader =
        shader_load("shaders/screen.vert", "shaders/screen.frag");
    GLint u_view_proj = glGetUniformLocation(world_shader, "u_view_proj");
    GLint u_camera = glGetUniformLocation(world_shader, "u_camera");
    GLint u_fog = glGetUniformLocation(world_shader, "u_fog");
    GLint u_dither = glGetUniformLocation(world_shader, "u_dither");
    GLint u_model = glGetUniformLocation(world_shader, "u_model");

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

    RenderTarget target = target_create(PS2_WIDTH, PS2_HEIGHT);
    game.player = player_spawn();

    RenderParams params = (RenderParams){.target = &target,
                                         .world_shader = world_shader,
                                         .screen_shader = screen_shader,
                                         .u_view_proj = u_view_proj,
                                         .u_camera = u_camera,
                                         .u_fog = u_fog,
                                         .u_dither = u_dither,
                                         .u_model = u_model};
    glGenVertexArrays(1, &params.empty_vao);

    double last = glfwGetTime();
    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();

        double now = glfwGetTime();
        float dt = glm_min((float)(now - last), 0.05f);
        last = now;
        player_move(&game.player, axis(window, GLFW_KEY_W, GLFW_KEY_S),
                    axis(window, GLFW_KEY_D, GLFW_KEY_A),
                    glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS, dt);

        /* largest 4:3 rectangle that fits the window */
        int fb_w, fb_h;
        glfwGetFramebufferSize(window, &fb_w, &fb_h);
        compute_letterbox(fb_w, fb_h, &params.view_x, &params.view_y,
                          &params.view_w, &params.view_h);

        /* black bars */
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        render_world_pass(&game, &world, &params, props, prop_count);
        render_screen_pass(&game, &params);
        glfwSwapBuffers(window);
    }

    glDeleteVertexArrays(1, &params.empty_vao);
    target_destroy(&target);
    model_destroy(&crate);
    model_destroy(&monkey);
    model_destroy(&ship);
    world_destroy(&world);
    glDeleteProgram(world_shader);
    glDeleteProgram(screen_shader);
    glfwDestroyWindow(window);
    glfwTerminate();
    return EXIT_SUCCESS;
}
