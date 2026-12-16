#ifndef RENDERER_H
#define RENDERER_H

#include "world.h"
#include "prop.h"
#include <stdbool.h>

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
    bool ps2_mode, wireframe, draw_colliders;
    GLuint world_shader, screen_shader;
    GLint u_view_proj, u_camera, u_fog, u_dither, u_model;
    GLuint empty_vao;
    Camera camera;
    Mesh box_mesh;
    GLuint red;
} Renderer;

RenderTarget target_create(int width, int height);
void target_destroy(RenderTarget *t);

Renderer renderer_init(void);
void renderer_destroy(Renderer *params);
void render(const World *world, Renderer *params, const Prop *props, int prop_count);

#endif
