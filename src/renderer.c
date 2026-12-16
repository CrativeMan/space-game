#include "renderer.h"
#include "world.h"
#include <GLFW/glfw3.h>
#include <stdio.h>
#include <stdlib.h>

// Private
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

void render(GLFWwindow *window, Game *game, World *world, RenderParams *params, Prop *props, int prop_count) {
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    render_world_pass(game, world, params, props, prop_count);
    render_screen_pass(game, params);
    glfwSwapBuffers(window);
}
