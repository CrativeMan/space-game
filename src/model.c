#include "model.h"
#include "gfx.h"
#include <cglm/mat3.h>
#include <cglm/mat4.h>
#include <cglm/types.h>
#include <cglm/vec3-ext.h>
#include <cglm/vec3.h>
#include <float.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-parameter"
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wsign-compare"
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"
#define CGLTF_IMPLEMENTATION
#include "../lib/cgltf.h"
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_ONLY_JPEG
#include "../lib/stb_img.h"
#pragma GCC diagnostic pop

static GLuint load_image(const cgltf_image *image, const char *dir) {
    int w, h, channels;
    unsigned char *pixels = NULL;

    if (image->buffer_view) {
        const cgltf_buffer_view *view = image->buffer_view;
        const unsigned char *bytes =
            (const unsigned char *)view->buffer->data + view->offset;
        pixels =
            stbi_load_from_memory(bytes, (int)view->size, &w, &h, &channels, 3);
    } else if (image->uri && strncmp(image->uri, "data:", 5) != 0) {
        char uri[512], path[1024];
        snprintf(uri, sizeof uri, "%s", image->uri);
        cgltf_decode_uri(uri);
        snprintf(path, sizeof path, "%s%s", dir, uri);
        pixels = stbi_load(path, &w, &h, &channels, 3);
    }

    if (!pixels) {
        fprintf(stderr, "model: cannot load an image (%s)\n",
                stbi_failure_reason());
        return 0;
    }

    GLuint texture = texture_create_rgb(w, h, pixels);
    stbi_image_free(pixels);
    return texture;
}

static const cgltf_accessor *find_attribute(const cgltf_primitive *prim,
                                            cgltf_attribute_type type) {
    for (cgltf_size i = 0; i < prim->attributes_count; i++)
        if (prim->attributes[i].type == type && prim->attributes[i].index == 0)
            return prim->attributes[i].data;
    return NULL;
}

// One primitive becomes one Mesh
static int add_primitive(Model *model, const cgltf_primitive *prim, mat4 world,
                         GLuint texture) {
    const cgltf_accessor *pos =
        find_attribute(prim, cgltf_attribute_type_position);
    const cgltf_accessor *nrm =
        find_attribute(prim, cgltf_attribute_type_normal);
    const cgltf_accessor *uvs =
        find_attribute(prim, cgltf_attribute_type_texcoord);
    const cgltf_accessor *col =
        find_attribute(prim, cgltf_attribute_type_color);
    if (prim->type != cgltf_primitive_type_triangles || !pos)
        return 0;

    float tint[3] = {
        1.f,
        1.f,
        1.f,
    };
    if (prim->material && prim->material->has_pbr_metallic_roughness)
        memcpy(tint, prim->material->pbr_metallic_roughness.base_color_factor,
               sizeof tint);

    mat3 normal_matrix;
    glm_mat4_pick3(world, normal_matrix);
    glm_mat3_inv(normal_matrix, normal_matrix);
    glm_mat3_transpose(normal_matrix);
    int flip = glm_mat4_det(world) < 0.f;

    cgltf_size count = prim->indices ? prim->indices->count : pos->count;
    Vertex *v = calloc(count, sizeof *v);
    if (!v)
        return 0;

    for (cgltf_size i = 0; i < count; i++) {
        cgltf_size index =
            prim->indices ? cgltf_accessor_read_index(prim->indices, i) : i;
        float raw[16] = {0};
        Vertex *out = &v[flip ? (i / 3) * 3 + (2 - i % 3) : i];

        cgltf_accessor_read_float(pos, index, raw, 16);
        vec3 p = {raw[0], raw[1], raw[2]};
        glm_mat4_mulv3(world, p, 1.f, out->pos);

        if (nrm) {
            cgltf_accessor_read_float(nrm, index, raw,  16);
            vec3 n = {raw[0], raw[1], raw[2]};
            glm_mat3_mulv(normal_matrix, n, n);
            glm_vec3_normalize_to(n, out->normal);
        }
        if (uvs) {
            cgltf_accessor_read_float(uvs, index, raw, 16);
            out->uv[0] = raw[0];
            out->uv[1] = raw[1];
        }
        float c[3] = {1.f, 1.f, 1.f};
        if (col) {
            cgltf_accessor_read_float(col, index, raw, 16);
            memcpy(c, raw, sizeof c);
        }
        for (int k = 0; k < 3; k++)
            out->color[k] = c[k] * tint[k];

        glm_vec3_minv(model->bounds.min, out->pos, model->bounds.min);
        glm_vec3_maxv(model->bounds.max, out->pos, model->bounds.max);
    }

    if (!nrm) {
        for (cgltf_size i = 0; i + 2 < count; i += 3) {
            vec3 a, b, n;
            glm_vec3_sub(v[i + 1].pos, v[i].pos, a);
            glm_vec3_sub(v[i + 2].pos, v[i].pos, b);
            glm_vec3_cross(a, b, n);
            glm_vec3_normalize(n);
            for (int k = 0; k < 3; k++)
                glm_vec3_copy(n, v[i + k].normal);
        }
    }

    model->parts[model->part_count++] =
        (ModelPart){.mesh = mesh_create(v, (GLsizei)count), .texture = texture};
    free(v);
    return 1;
}

Model model_load(const char *path) {
    Model model = {0};
    glm_vec3_broadcast(FLT_MAX, model.bounds.min);
    glm_vec3_broadcast(-FLT_MAX, model.bounds.max);

    cgltf_options options = {0};
    cgltf_data *data = NULL;
    if (cgltf_parse_file(&options, path, &data) != cgltf_result_success) {
        fprintf(stderr, "model: cannont parse %s\n", path);
        return model;
    }
    if (cgltf_load_buffers(&options, data, path) != cgltf_result_success ||
        cgltf_validate(data) != cgltf_result_success) {
        fprintf(stderr, "model: %s has missing buffers or is not valid glTF\n",
                path);
        cgltf_free(data);
        return model;
    }

    char dir[1024] = "";
    const char *slash = strrchr(path, '/');
    if (slash)
        snprintf(dir, sizeof dir, "%.*s", (int)(slash - path + 1), path);

    size_t max_parts = 0;
    for (cgltf_size n = 0; n < data->nodes_count; n++)
        if (data->nodes[n].mesh)
            max_parts += data->nodes[n].mesh->primitives_count;

    model.parts = calloc(max_parts ? max_parts :1, sizeof *model.parts);
    model.textures  = calloc(data->images_count + 1, sizeof *model.textures);
    if (!model.parts || !model.textures)
        abort();

    unsigned char white[3] = {255, 255,255};
    GLuint white_texture = texture_create_rgb(1,1,white);
    model.textures[model.texture_count++] = white_texture;

    GLuint *by_image = calloc(data->images_count +1, sizeof *by_image);

    for (cgltf_size n = 0; n < data->nodes_count; n++) {
        const cgltf_node *node = &data->nodes[n];
        if (!node->mesh)
            continue;
        mat4 world;
        cgltf_node_transform_world(node, (float *)world);

        for (cgltf_size p = 0; p < node->mesh->primitives_count; p++) {
            const cgltf_primitive *prim = &node->mesh->primitives[p];
            GLuint texture = white_texture;
            if (prim->material && prim->material->has_pbr_metallic_roughness) {
                const cgltf_texture *t = prim->material->pbr_metallic_roughness.base_color_texture.texture;
                if (t && t->image) {
                    cgltf_size slot = (cgltf_size)(t->image - data->images);
                    if (!by_image[slot]) {
                        by_image[slot] = load_image(t->image, dir);
                        if (by_image[slot])
                            model.textures[model.texture_count++] = by_image[slot];
                    }
                    if (by_image[slot])
                        texture = by_image[slot];
                }
            }
            add_primitive(&model, prim, world, texture);
        }
    }

    free(by_image);
    cgltf_free(data);
    printf("model: %s, %d parts, min: %f %f %f, max: %f %f %f\n", path, model.part_count, model.bounds.min[0], model.bounds.min[1], model.bounds.min[2], model.bounds.max[0], model.bounds.max[1], model.bounds.max[2]);
    return model;
}

void model_draw(const Model *model) {
    glActiveTexture(GL_TEXTURE0);
    for (int i = 0; i < model->part_count; i++) {
        glBindTexture(GL_TEXTURE_2D, model->parts[i].texture);
        mesh_draw(&model->parts[i].mesh);
    }
}

void model_destroy(Model *model) {
    for (int i = 0; i <model->part_count; i++)
        mesh_destroy(&model->parts[i].mesh);
    glDeleteTextures(model->texture_count, model->textures);
    free(model->parts);
    free(model->textures);
    *model = (Model) {0};
}
