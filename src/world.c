#include "world.h"
#include "math_helpers.h"
#include "collision.h"

#include <cglm/cglm.h>
#include <math.h>
#include <stdlib.h>

#define CELL (2.0f * WORLD_HALF / CELLS)
#define TEX 128
#define RUINS 90

/* ---- textures ---------------------------------------------------------- */

static GLuint make_texture(const float base[3], float contrast, int cracks) {
    static unsigned char pixels[TEX * TEX * 3];
    for (int y = 0; y < TEX; y++) {
        for (int x = 0; x < TEX; x++) {
            float u = (float)x / TEX, v = (float)y / TEX;
            float n = 0.5f * noise(u * 8, v * 8, 8) +
                      0.3f * noise(u * 32, v * 32, 32) + 0.2f * hash(x, y);
            float shade = 1.0f + (n - 0.5f) * contrast;
            if (cracks && fabsf(noise(u * 6, v * 6, 6) - 0.5f) < 0.02f)
                shade *= 0.6f;
            for (int c = 0; c < 3; c++)
                pixels[(y * TEX + x) * 3 + c] = (unsigned char)glm_clamp(
                    base[c] * shade * 255.0f, 0.0f, 255.0f);
        }
    }
    return texture_create(TEX, pixels);
}

/* ---- height map -------------------------------------------------------- */

/* the terrain formula; only used once, to fill World.heights */
static float generate_height(int i, int j) {
    float x = (float)i, z = (float)j;
    return 5.0f * noise(x / 24.0f, z / 24.0f, 0) +
           1.2f * noise(x / 7.0f, z / 7.0f, 0) +
           0.25f * noise(x / 2.0f, z / 2.0f, 0);
}

static int clamp_corner(int v) { return v < 0 ? 0 : (v > CELLS ? CELLS : v); }

/* height at a grid corner; corners past the edge use the nearest edge corner */
static float height_at(const World *world, int i, int j) {
    return world->heights[clamp_corner(j)][clamp_corner(i)];
}

float world_height(const World *world, float x, float z) {
    float gx = glm_clamp((x + WORLD_HALF) / CELL, 0.0f, CELLS - 0.001f);
    float gz = glm_clamp((z + WORLD_HALF) / CELL, 0.0f, CELLS - 0.001f);
    int i = (int)gx, j = (int)gz;
    float fx = gx - (float)i, fz = gz - (float)j;

    /* same triangle split as the mesh, so feet match what you see */
    float h10 = height_at(world, i + 1, j), h01 = height_at(world, i, j + 1);
    if (fx + fz <= 1.0f) {
        float h00 = height_at(world, i, j);
        return h00 + (h10 - h00) * fx + (h01 - h00) * fz;
    }
    float h11 = height_at(world, i + 1, j + 1);
    return h11 + (h01 - h11) * (1.0f - fx) + (h10 - h11) * (1.0f - fz);
}

/* ---- ground ------------------------------------------------------------ */

static Vertex ground_vertex(const World *world, int i, int j) {
    float x = -WORLD_HALF + (float)i * CELL, z = -WORLD_HALF + (float)j * CELL;
    vec3 normal = {height_at(world, i - 1, j) - height_at(world, i + 1, j),
                   2.0f * CELL,
                   height_at(world, i, j - 1) - height_at(world, i, j + 1)};
    glm_vec3_normalize(normal);
    /* large rusty and pale patches, painted into the vertices */
    float t = noise((float)i / 11.0f, (float)j / 11.0f, 0);
    float shade = 0.75f + 0.5f * noise((float)i / 3.0f, (float)j / 3.0f, 0);
    return (Vertex){
        .pos = {x, height_at(world, i, j), z},
        .normal = {normal[0], normal[1], normal[2]},
        .uv = {x / 4.0f, z / 4.0f},
        .color = {shade * glm_lerp(1.1f, 0.95f, t),
                  shade * glm_lerp(0.9f, 1.0f, t),
                  shade * glm_lerp(0.8f, 1.0f, t)},
    };
}

static Mesh make_ground(const World *world) {
    int count = CELLS * CELLS * 6, n = 0;
    Vertex *v = malloc((size_t)count * sizeof *v);
    if (!v)
        abort();
    for (int j = 0; j < CELLS; j++) {
        for (int i = 0; i < CELLS; i++) {
            v[n++] = ground_vertex(world, i, j);
            v[n++] = ground_vertex(world, i, j + 1);
            v[n++] = ground_vertex(world, i + 1, j);
            v[n++] = ground_vertex(world, i + 1, j);
            v[n++] = ground_vertex(world, i, j + 1);
            v[n++] = ground_vertex(world, i + 1, j + 1);
        }
    }
    Mesh mesh = mesh_create(v, count);
    free(v);
    return mesh;
}

/* ---- ruins ------------------------------------------------------------- */
typedef struct {
    float x, z, base, w, h, d, yaw;
} Ruin;

/* append one box standing on the ground, rotated around the y axis */
static int add_box(const World *world, Vertex *out, const Ruin *r) {
    static const float faces[5][4][3] = {
        /* no bottom face */
        {{-1, 0, 1}, {1, 0, 1}, {1, 1, 1}, {-1, 1, 1}},     /* front */
        {{1, 0, -1}, {-1, 0, -1}, {-1, 1, -1}, {1, 1, -1}}, /* back */
        {{1, 0, 1}, {1, 0, -1}, {1, 1, -1}, {1, 1, 1}},     /* right */
        {{-1, 0, -1}, {-1, 0, 1}, {-1, 1, 1}, {-1, 1, -1}}, /* left */
        {{-1, 1, 1}, {1, 1, 1}, {1, 1, -1}, {-1, 1, -1}},   /* top */
    };
    static const float normals[5][3] = {
        {0, 0, 1}, {0, 0, -1}, {1, 0, 0}, {-1, 0, 0}, {0, 1, 0},
    };
    static const int order[6] = {0, 1, 2, 0, 2, 3};

    float s = sinf(r->yaw), c = cosf(r->yaw);

    int n = 0;
    for (int f = 0; f < 5; f++) {
        for (int k = 0; k < 6; k++) {
            const float *p = faces[f][order[k]];
            const float *nr = normals[f];
            float lx = p[0] * r->w * 0.5f, ly = p[1] * r->h, lz = p[2] * r->d * 0.5f;
            float shade =
                p[1] > 0.5f ? 1.0f : 0.45f; /* fake ambient occlusion */
            float u = f == 2 || f == 3 ? lz : lx;
            float v = f == 4 ? lz : ly;
            out[n++] = (Vertex){
                .pos = {r->x + lx * c + lz * s, r->base + ly, r->z - lx * s + lz * c},
                .normal = {nr[0] * c + nr[2] * s, nr[1],
                           -nr[0] * s + nr[2] * c},
                .uv = {u / 3.0f, v / 3.0f},
                .color = {shade, shade, shade},
            };
        }
    }
    return n;
}

static Collider ruin_collider(const Ruin *r) {
    return collider_make((vec3){r->x, r->base + r->h * 0.5f, r->z},
                         (vec3){r->w * 0.5f, r->h * 0.5f, r->d * 0.5f},
                         r->yaw);
}

static Mesh make_ruins(World *world) {
    static Vertex v[RUINS * 30];
    int n = 0;
    for (int i = 0; i < RUINS; i++) {
        float x = (hash(i, 1) - 0.5f) * 1.8f * WORLD_HALF;
        float z = (hash(i, 2) - 0.5f) * 1.8f * WORLD_HALF;
        if (fabsf(x) < 6.0f && fabsf(z) < 6.0f)
            continue; /* keep the spawn point clear */
        float tall = hash(i, 3);
        Ruin r = {
            .x = x,
            .z = z,
            .base = world_height(world, x, z) - 0.8f, /* half buried */
            .w = 1.0f + 4.0f * hash(i, 4),
            .h = 1.5f + 9.0f * tall * tall,
            .d = 0.6f + 2.0f * hash(i, 5),
            .yaw = 6.2832f * hash(i, 6),
        };
        n += add_box(world, v + n, &r);
        colliders_add(&world->colliders, ruin_collider(&r));
    }
    return mesh_create(v, n);
}

/* ---- public ------------------------------------------------------------ */

World world_create(void) {
    static const float dirt[3] = {0.55f, 0.40f, 0.26f};
    static const float concrete[3] = {0.52f, 0.50f, 0.46f};

    World world = {0};

    /* the height map comes first: the meshes below read from it */
    for (int j = 0; j <= CELLS; j++)
        for (int i = 0; i <= CELLS; i++)
            world.heights[j][i] = generate_height(i, j);

    world.ground = make_ground(&world);
    world.ruins = make_ruins(&world);
    world.dirt = make_texture(dirt, 0.7f, 0);
    world.concrete = make_texture(concrete, 0.5f, 1);
    return world;
}

void world_draw(const World *world) {
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, world->dirt);
    mesh_draw(&world->ground);
    glBindTexture(GL_TEXTURE_2D, world->concrete);
    mesh_draw(&world->ruins);
}

void world_destroy(World *world) {
    mesh_destroy(&world->ground);
    mesh_destroy(&world->ruins);
    glDeleteTextures(1, &world->dirt);
    glDeleteTextures(1, &world->concrete);
}
