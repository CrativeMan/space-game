#ifndef RENDERER_H
#define RENDERER_H

#include "main.h"
#include "world.h"
#include <GLFW/glfw3.h>
#include <epoxy/gl.h>

#define ASPECT (4.0f / 3.0f)

static const float FOG[3] = {21 / 31.0f, 15 / 31.0f, 10 / 31.0f};

typedef struct {
    GLuint fbo, color, depth;
    int width, height;
} RenderTarget;

typedef struct {
    RenderTarget *target;
    int view_x, view_y, view_w, view_h;
    GLuint world_shader, screen_shader;
    GLint u_view_proj, u_camera, u_fog, u_dither, u_model;
    GLuint empty_vao;
} RenderParams;

typedef struct {
    RenderParams params;
} Renderer;

RenderTarget target_create(int width, int height);
void target_destroy(RenderTarget *t);
void render(GLFWwindow *window, Game *game, World *world, RenderParams *params, Prop *props, int prop_count);

#endif
