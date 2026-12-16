#ifndef RENDERER_H
#define RENDERER_H

#include "world.h"
#include "prop.h"
#include <GLFW/glfw3.h>
#include <epoxy/gl.h>

#define ASPECT (4.0f / 3.0f)

#define PS2_WIDTH 640
#define PS2_HEIGHT 448

extern const float FOG[3];

typedef struct {
    GLuint fbo, color, depth;
    int width, height;
} RenderTarget;

typedef struct {
    mat4 view;
    vec3 pos;
} Camera;

typedef struct {
    RenderTarget target;
    int view_x, view_y, view_w, view_h;
    bool ps2_mode;
    GLuint world_shader, screen_shader;
    GLint u_view_proj, u_camera, u_fog, u_dither, u_model;
    GLuint empty_vao;
    Camera camera;
} RenderParams;

RenderTarget target_create(int width, int height);
void target_destroy(RenderTarget *t);

RenderParams renderer_init(void);
void renderer_destroy(RenderParams *params);
void render(GLFWwindow *window, World *world, RenderParams *params, Prop *props, int prop_count);

#endif
