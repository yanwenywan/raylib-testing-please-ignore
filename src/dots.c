#include "dots.h"
#include "constants.h"
#include "raylib.h"
#include "raymath.h"
#include "stb_ds.h"
#include "util.h"
#include <stdio.h>

static const int WORLD_WIDTH = 1600;
static const int WORLD_HEIGHT = 1000;

typedef struct Dot {
    Vector2 pos;
    Color colour;
} Dot;

typedef struct {
    Camera2D camera;
    Dot* dots;
} State;

Screen dotsScreen = {
    &Dots_init,
    &Dots_update,
    &Dots_draw,
    &Dots_unload,
    false
};

static State state;

void Dots_init() {
    state = (State){
        initialiseScaledCamera(WORLD_WIDTH, WORLD_HEIGHT),
        nullptr
    };
}

void Dots_update([[maybe_unused]] float dt) {
    if (IsWindowResized()) {
        state.camera.zoom = calculateScreenZoom(WORLD_WIDTH, WORLD_HEIGHT);
    }
    if (IsKeyPressed(KEY_ESCAPE)) {
        changeScreen(MENU_SCREEN);
    }

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        Vector2 mouseScreenPos = GetMousePosition();
        Vector2 mouseWorldPos = GetScreenToWorld2D(mouseScreenPos, state.camera);
        printf("Mouse clicked at screen(%.1f, %.1f) world(%.1f, %.1f)\n",
            mouseScreenPos.x, mouseScreenPos.y, mouseWorldPos.x, mouseWorldPos.y);
    }

    if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
        // if equal to last, do not create
        if (arrlen(state.dots) == 0 || 
            !Vector2Equals(getMousePosWorld(state.camera), 
                           arrlast(state.dots).pos)) {
            Dot dot = { getMousePosWorld(state.camera), 
                ColorFromHSV((float)(arrlen(state.dots) % 360), 0.8f, 0.9f) };
            arrput(state.dots, dot);
        }
    }

    if (IsKeyPressed(KEY_C)) {
        arrclear(state.dots);
    }
}

void Dots_draw() {
    BeginDrawing();
    ClearBackground(RAYWHITE);
    
    BeginMode2D(state.camera);
    for (int i = 0; i < arrlen(state.dots); i++) {
        DrawCircleV(state.dots[i].pos, 4, state.dots[i].colour);
    }
    DrawText(TextFormat("dots: %d  (C to clear)", 
        (int)arrlen(state.dots)), 10, 10, 20, DARKGRAY);
    EndMode2D();
    
    EndDrawing();
}

void Dots_unload() {
    arrfree(state.dots);
}

