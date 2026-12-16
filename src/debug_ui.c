#include "debug_ui.h"
#include "player.h"
#include "world.h"
#include <GLFW/glfw3.h>
#include <stdio.h>

#define CIMGUI_DEFINE_ENUMS_AND_STRUCTS
#include "../lib/cimgui/cimgui.h"
#define CIMGUI_USE_GLFW
#define CIMGUI_USE_OPENGL3
#include "../lib/cimgui/cimgui_impl.h"

#define HISTORY 180

static GLFWwindow *win;

static struct {
    bool visible;
    float frame_ms[HISTORY]; // Ring Buffer
    int head;
    float fps_smooth;
    float ms_min, ms_max;
    bool show_demo;
    bool vsync;
    float speed_scale;
} ui = {.visible = true, .vsync = true, .speed_scale = 1.f};

static const ImVec2 ZERO = {0, 0};

void debug_ui_init(GLFWwindow *window) {
    igCreateContext(NULL);
    ImGuiIO *io = igGetIO_Nil();
    io->IniFilename = NULL;
    igStyleColorsDark(NULL);

    io->ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;
    win = window;

    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330 core");
}

void debug_ui_shutdown(void) {
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    igDestroyContext(NULL);
}

void debug_ui_begin(void) {
    ImGuiIO *io = igGetIO_Nil();
    if (glfwGetInputMode(win, GLFW_CURSOR)==GLFW_CURSOR_DISABLED)
        io->ConfigFlags |= ImGuiConfigFlags_NoMouse;
    else
        io->ConfigFlags &= ~ImGuiConfigFlags_NoMouse;

    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    igNewFrame();
}

void debug_ui_render(void) {
    igRender();
    ImGui_ImplOpenGL3_RenderDrawData(igGetDrawData());
}

bool debug_ui_wants_mouse(void) { return igGetIO_Nil()->WantCaptureMouse; }
bool debug_ui_wants_keyboard(void) {
    return igGetIO_Nil()->WantCaptureKeyboard;
}
void debug_ui_toggle(void) { ui.visible = !ui.visible; }
bool debug_ui_visible(void) { return ui.visible; }

static void row_text(const char *label, const char *fmt, ...)
    __attribute__((format(printf, 2, 3)));
static void row_text(const char *label, const char *fmt, ...) {
    char buf[128];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, sizeof buf, fmt, args);
    va_end(args);
    igTableNextRow(0, 0);
    igTableNextColumn();
    igTextDisabled("%s", label);
    igTableNextColumn();
    igText("%s", buf);
}

static bool table_begin(const char *id) {
    if (!igBeginTable(id, 2, ImGuiTableFlags_SizingStretchProp, ZERO, 0))
        return false;
    igTableSetupColumn("k", ImGuiTableColumnFlags_WidthFixed, 110.f, 0);
    igTableSetupColumn("v", ImGuiTableColumnFlags_WidthStretch, 0, 0);
    return true;
}

static void frame_stats(float dt) {
    ui.frame_ms[ui.head] = dt * 1000.f;
    ui.head = (ui.head + 1) % HISTORY;

    float sum = 0, mn = 1e9f, mx = 0;
    for (int i = 0; i < HISTORY; i++) {
        float v = ui.frame_ms[i];
        if (v <= 0)
            continue;
        sum += v;
        if (v < mn)
            mn = v;
        if (v > mx)
            mx = v;
    }
    float avg = sum / HISTORY;
    ui.fps_smooth = avg > 0 ? 1000.f / avg : 0;
    ui.ms_min = mn > 1e8f ? 0 : mn;
    ui.ms_max = mx;
}

static void section_performance(float dt) {
    frame_stats(dt);
    ImVec4 col = ui.fps_smooth >= 55   ? (ImVec4){0.4f, 1.f, 0.4f, 1}
                 : ui.fps_smooth >= 30 ? (ImVec4){1.f, 0.8f, 0.2f, 1}
                                       : (ImVec4){1.f, 0.3f, 0.3f, 1};
    igTextColored(col, "%.0f FPS", ui.fps_smooth);
    igSameLine(0, 8);
    igTextDisabled("(%.2f ms, min %.2f, max %.2f)", dt * 1000.f, ui.ms_min,
                   ui.ms_max);

    igPlotLines_FloatPtr("##ft", ui.frame_ms, HISTORY, ui.head, NULL, 0.f,
                         33.3f, (ImVec2){-1, 50}, sizeof(float));
    if (igIsItemHovered(0))
        igSetTooltip("frame time in ms, 0-33ms range");

    if (igCheckbox("vsync", &ui.vsync))
        glfwSwapInterval(ui.vsync ? 1 : 0);
}

static void section_player(Game *g) {
    Player *p = &g->player;
    if (table_begin("player")) {
        row_text("mode", "%s", p->flying ? "FLYING" : (p->on_ground ? "grounded" : "airborne"));
        row_text("yaw & pitch", "%.1f° / %.1f°", glm_deg(p->yaw), glm_deg(p->pitch));
        row_text("vel_y", "%.2f m/s", p->vel_y);
        float floor_y = world_height(&g->world, p->pos[0], p->pos[2]);
        row_text("ground_below", "%.2f m", floor_y);
        row_text("height above", "%.2f", p->pos[1] - floor_y);
        igEndTable();
    }
    igSetNextItemWidth(-1);
    igDragFloat3("##pos", p->pos, 0.05f, -WORLD_HALF, WORLD_HALF, "%.2f", 0);
    if (igIsItemHovered(0))
        igSetTooltip("eye position (x, y, z), drag or ctrl+click to type");

    if (igButton(p->flying ? "Land (F)" : "Fly (F)", ZERO))
        player_toggle_fly(p);
    igSameLine(0, 6);
    if (igButton("Respawn", ZERO))
        *p = player_spawn(&g->world);
}

static void section_renderer(Game *g) {
    Renderer *r = &g->params;
    igCheckbox("PS2 look (F1)", &r->ps2_mode);
    igCheckbox("wireframe", &r->wireframe);
    igCheckbox("colliders", &r->draw_colliders);

    if (table_begin("rend")) {
        row_text("render target", "%d x %d", r->target.width, r->target.height);
        row_text("viewport", "%d x %d at (%d, %d)", r->view_w, r->view_h, r->view_x, r->view_y);
        row_text("camera", "%.1f %.1f %.1f", r->camera.pos[0], r->camera.pos[1], r->camera.pos[2]);
        igEndTable();
    }
}

static long model_vertices(const Model *m) {
    long n = 0;
    for (int i = 0; i < m->part_count; i++)
        n += m->parts[i].mesh.count;
    return n;
}

static void model_row(const char *name, const Model *m) {
    igTableNextRow(0, 0);
    igTableNextColumn();
    igText("%s", name);
    igTableNextColumn();
    igText("%d", m->part_count);
    igTableNextColumn();
    igText("%d", m->texture_count);
    igTableNextColumn();
    igText("%ld", model_vertices(m));
    igTableNextColumn();
    igText("%ld", model_vertices(m) / 3);
}

static void section_models(Game *g) {
    if (igBeginTable("models", 5, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg, ZERO, 0)) {
        igTableSetupColumn("model", 0, 0, 0);
        igTableSetupColumn("parts", 0, 0, 0);
        igTableSetupColumn("tex", 0, 0, 0);
        igTableSetupColumn("verts", 0, 0, 0);
        igTableSetupColumn("tris", 0, 0, 0);
        igTableHeadersRow();
        model_row("crate", &g->crate);
        model_row("monkey", &g->monkey);
        model_row("ship", &g->ship);
        igEndTable();
    }

    igSeparatorText("props");
    const Model *models[] = {&g->crate, &g->monkey, &g->ship};
    const char *names[] = {"crate", "monkey", "ship"};
    for (int i = 0; i < g->prop_count; i++) {
        Prop *pr = &g->props[i];
        const char *name = "?";
        for (int k = 0; k < 3; k++)
            if (pr->model == models[k]) name = names[k];

        igPushID_Int(i);
        igText("#%d %s", i, name);
        igSameLine(0, 8);
        /* the translation lives in the last column of the matrix */
        igSetNextItemWidth(-1);
        igDragFloat3("##t", pr->transform[3], 0.05f, -WORLD_HALF, WORLD_HALF, "%.2f", 0);
        igPopID();
    }
}

static void section_world(Game *g) {
    const World *w = &g->world;
    if (table_begin("world")) {
        row_text("colliders", "%d / %d", w->colliders.count, MAX_COLLIDERS);
        row_text("size", "%.0f x %.0f m", WORLD_HALF * 2, WORLD_HALF * 2);
        row_text("cells", "%d x %d", CELLS, CELLS);
        row_text("ground tris", "%d", w->ground.count / 3);
        row_text("ruins tris", "%d", w->ruins.count / 3);
        float lo = 1e9f, hi = -1e9f;
        for (int z = 0; z <= CELLS; z++)
            for (int x = 0; x <= CELLS; x++) {
                float h = w->heights[z][x];
                if (h < lo) lo = h;
                if (h > hi) hi = h;
            }
        row_text("height range", "%.2f .. %.2f m", lo, hi);
        igEndTable();
    }
}

static void section_gl(void) {
    if (table_begin("gl")) {
        row_text("renderer", "%s", (const char *)glGetString(GL_RENDERER));
        row_text("version", "%s", (const char *)glGetString(GL_VERSION));
        GLint tex_max = 0;
        glGetIntegerv(GL_MAX_TEXTURE_SIZE, &tex_max);
        row_text("max texture", "%d", tex_max);
        GLenum err = glGetError();
        row_text("glGetError", err == GL_NO_ERROR ? "none" : "0x%04X", err);
        igEndTable();
    }
}

static bool header(const char *label, bool open) {
    igSetNextItemOpen(open, ImGuiCond_Once);
    return igCollapsingHeader_TreeNodeFlags(label, 0);
}

void debug_ui_draw(Game *g, float dt) {
    if (!ui.visible)
        return;

    igSetNextWindowPos((ImVec2){10, 10}, ImGuiCond_FirstUseEver, ZERO);
    igSetNextWindowSize((ImVec2){360, 560}, ImGuiCond_FirstUseEver);
    igSetNextWindowBgAlpha(0.85f);
    if (igBegin("debug  (F3)", &ui.visible, 0)) {
        if (header("Performance", true)) section_performance(dt);
        if (header("Player", true)) section_player(g);
        if (header("Renderer", true)) section_renderer(g);
        if (header("Models", false)) section_models(g);
        if (header("World", false)) section_world(g);
        if (header("OpenGL", false)) section_gl();
        if (header("ImGui", false)) igCheckbox("demo window", &ui.show_demo);
    }
    igEnd();

    if (ui.show_demo)
        igShowDemoWindow(&ui.show_demo);
}
