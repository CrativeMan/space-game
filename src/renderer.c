#include "renderer.h"
#include "gfx.h"
#include <cglm/affine-pre.h>
#include <cglm/mat4.h>
#include <cglm/vec3.h>
#include <epoxy/gl_generated.h>
#include <stdio.h>
#include <stdlib.h>

const float FOG[3] = {21 / 31.0f, 15 / 31.0f, 10 / 31.0f};

// Private
static Vertex cube_vertex(int corner) {
    Vertex v = {0};
    v.pos[0] = (corner & 1) ? 0.5f : -0.5f;
    v.pos[1] = (corner & 2) ? 0.5f : -0.5f;
    v.pos[2] = (corner & 4) ? 0.5f : -0.5f;
    v.normal[1] = 1.f;
    v.color[0] = 1.f;
    v.color[1] = 1.f;
    v.color[2] = 1.f;
    return v;
}

static Mesh box_mesh_create(void) {
    static const int faces[6][4] = {
        {1, 3, 7, 5}, {0, 2, 6, 4}, {2, 3, 7, 6},
        {0, 1, 5, 4}, {4, 5, 7, 6}, {0, 1, 3, 2},
    };
    static const int tri[6] = {0, 1, 2, 0, 2, 3};

    Vertex v[36];
    int n = 0;
    for (int f = 0; f < 6; f++)
        for (int t = 0; t < 6; t++)
            v[n++] = cube_vertex(faces[f][tri[t]]);
    return mesh_create(v, 36);
}

static void draw_collider_cages(const Renderer *params, const Prop *props,
                                int prop_count) {
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, params->red);
    glDisable(GL_CULL_FACE);
    glDisable(GL_DEPTH_TEST);
    glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);

    for (int i = 0; i < prop_count; i++) {
        Model *m = props[i].model;
        if (m->part_count == 0)
            continue;

        vec3 center, size;
        glm_vec3_center(m->bounds.min, m->bounds.max, center);
        glm_vec3_sub(m->bounds.max, m->bounds.min, size);

        mat4 mat;
        glm_mat4_copy((vec4 *)props[i].transform, mat);
        glm_translate(mat, center);
        glm_scale(mat, size);

        glUniformMatrix4fv(params->u_model, 1, GL_FALSE, (const float *)mat);
        mesh_draw(&params->box_mesh);
    }

    glPolygonMode(GL_FRONT_AND_BACK, params->wireframe ? GL_LINE : GL_FILL);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
}
static void render_world_pass(const World *world, Renderer *params,
                              const Prop *props, int prop_count) {
    mat4 identity = GLM_MAT4_IDENTITY_INIT;

    if (params->ps2_mode) {
        glBindFramebuffer(GL_FRAMEBUFFER, params->target.fbo);
        glViewport(0, 0, params->target.width, params->target.height);
    } else {
        glViewport(params->view_x, params->view_y, params->view_w,
                   params->view_h);
    }
    glEnable(GL_SCISSOR_TEST); /* so the clear leaves the bars black */
    if (params->ps2_mode)
        glScissor(0, 0, params->target.width, params->target.height);
    else
        glScissor(params->view_x, params->view_y, params->view_w,
                  params->view_h);
    glClearColor(FOG[0], FOG[1], FOG[2], 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glDisable(GL_SCISSOR_TEST);

    mat4 proj, view_proj;
    glm_perspective(glm_rad(60.0f), ASPECT, 0.1f, 200.0f, proj);
    glm_mat4_mul(proj, params->camera.view, view_proj);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glUseProgram(params->world_shader);
    glUniformMatrix4fv(params->u_view_proj, 1, GL_FALSE,
                       (const float *)view_proj);
    glUniform3fv(params->u_camera, 1, params->camera.pos);
    glUniform3fv(params->u_fog, 1, FOG);
    glUniform1i(params->u_dither, params->ps2_mode);
    glUniformMatrix4fv(params->u_model, 1, GL_FALSE, (const float *)identity);
    world_draw(world);
    for (int i = 0; i < prop_count; i++) {
        glUniformMatrix4fv(params->u_model, 1, GL_FALSE,
                           (const float *)props[i].transform);
        model_draw(props[i].model);
    }

    if (params->draw_colliders)
        draw_collider_cages(params, props, prop_count);
}

static void render_screen_pass(Renderer *params) {
    if (params->ps2_mode) {
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glViewport(params->view_x, params->view_y, params->view_w,
                   params->view_h);
        glDisable(GL_DEPTH_TEST);
        glDisable(GL_CULL_FACE);
        glUseProgram(params->screen_shader);
        glBindTexture(GL_TEXTURE_2D, params->target.color);
        glBindVertexArray(params->empty_vao);
        glDrawArrays(GL_TRIANGLES, 0, 3);
    }
}

// Public
RenderTarget target_create(int width, int height) {
    RenderTarget t = {.width = width, .height = height};

    glGenTextures(1, &t.color);
    glBindTexture(GL_TEXTURE_2D, t.color);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, width, height, 0, GL_RGB,
                 GL_UNSIGNED_BYTE, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    glGenRenderbuffers(1, &t.depth);
    glBindRenderbuffer(GL_RENDERBUFFER, t.depth);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, width, height);

    glGenFramebuffers(1, &t.fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, t.fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D,
                           t.color, 0);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT,
                              GL_RENDERBUFFER, t.depth);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        fprintf(stderr, "framebuffer incomplete\n");
        exit(EXIT_FAILURE);
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    return t;
}

void target_destroy(RenderTarget *t) {
    glDeleteFramebuffers(1, &t->fbo);
    glDeleteRenderbuffers(1, &t->depth);
    glDeleteTextures(1, &t->color);
}

Renderer renderer_init(void) {
    GLuint world_shader =
        shader_load("shaders/world.vert", "shaders/world.frag");
    GLuint screen_shader =
        shader_load("shaders/screen.vert", "shaders/screen.frag");

    Renderer params = (Renderer){
        .ps2_mode = true,
        .target = target_create(PS2_WIDTH, PS2_HEIGHT),
        .world_shader = world_shader,
        .screen_shader = screen_shader,
        .u_view_proj = glGetUniformLocation(world_shader, "u_view_proj"),
        .u_camera = glGetUniformLocation(world_shader, "u_camera"),
        .u_fog = glGetUniformLocation(world_shader, "u_fog"),
        .u_dither = glGetUniformLocation(world_shader, "u_dither"),
        .u_model = glGetUniformLocation(world_shader, "u_model")};

    glGenVertexArrays(1, &params.empty_vao);

    params.box_mesh = box_mesh_create();
    unsigned char red[3] = {255, 0, 0};
    params.red = texture_create_rgb(1, 1, red);

    return params;
}

void renderer_destroy(Renderer *params) {
    target_destroy(&params->target);
    glDeleteProgram(params->world_shader);
    glDeleteProgram(params->screen_shader);
    glDeleteVertexArrays(1, &params->empty_vao);
    mesh_destroy(&params->box_mesh);
    glDeleteTextures(1, &params->red);
}

void render(const World *world, Renderer *params, const Prop *props,
            int prop_count) {
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glPolygonMode(GL_FRONT_AND_BACK, params->wireframe ? GL_LINE : GL_FILL);
    render_world_pass(world, params, props, prop_count);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    render_screen_pass(params);
}
