#ifndef GFX_H
#define GFX_H

#include <epoxy/gl.h>

typedef struct {
    float pos[3];
    float normal[3];
    float uv[2];
    float color[3]; /* "baked" lighting and tint */
} Vertex;

typedef struct {
    GLuint vao, vbo;
    GLsizei count;
} Mesh;

typedef struct {
    GLuint fbo, color, depth;
    int width, height;
} RenderTarget;

GLuint shader_load(const char *vert_path, const char *frag_path);
Mesh mesh_create(const Vertex *vertices, GLsizei count);
void mesh_draw(const Mesh *mesh);
void mesh_destroy(Mesh *mesh);
GLuint texture_create(int size, const unsigned char *rgb);
GLuint texture_create_rgb(int width, int height, const unsigned char *rgb);
RenderTarget target_create(int width, int height);
void target_destroy(RenderTarget *target);

#endif
