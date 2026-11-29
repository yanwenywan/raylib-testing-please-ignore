#include "raylib.h"
#include "stb_ds.h"
#include "util.h"
#include "global.h"
#include "components/button.h"
#include "menu.h"

static const int WORLD_WIDTH = 1600;
static const int WORLD_HEIGHT = 1000;

Screen menuScreen = {
    &Menu_init,
    &Menu_update,
    &Menu_draw,
    &Menu_unload,
    false
};

static Camera2D camera;
static SimpleButton* buttonArrayList;

void switchToDotsScreen();
void switchToShaderScreen();
void switchToMingkwaiScreen();

void Menu_init() {
    camera = initialiseScaledCamera(WORLD_WIDTH, WORLD_HEIGHT);

    arrput(buttonArrayList, makeSimpleButton(
        (Rectangle){40, 100, 300, 120}, 
        &switchToDotsScreen, 
        PURPLE, RED, 
        makeSimpleText("Dots", 50, 110, 30, WHITE)
    ));
    arrput(buttonArrayList, makeSimpleButton(
        (Rectangle){360, 100, 300, 120}, 
        &switchToShaderScreen, 
        BLUE, RED, 
        makeSimpleText("Frag shader thing", 370, 110, 30, WHITE)
    ));
    arrpush(buttonArrayList, makeSimpleButton(
        (Rectangle){680, 100, 300, 120}, 
        &switchToMingkwaiScreen, 
        GREEN, RED, 
        makeSimpleText("Mingkwai\ntypewriter", 690, 110, 30, WHITE)
    ));
}

void Menu_update([[maybe_unused]] float dt) {
    if (IsWindowResized()) {
        camera.zoom = calculateScreenZoom(WORLD_WIDTH, WORLD_HEIGHT);
    }
    
    for (int i = 0; i < arrlen(buttonArrayList); i++) {
        Button_update(&buttonArrayList[i], camera);
    }
}

void Menu_draw() {
    BeginDrawing();
    ClearBackground(RAYWHITE);
    BeginMode2D(camera);

    DrawText("Menu of raylib experiments", 40, 40, 36, DARKGRAY);

    for (int i = 0; i < arrlen(buttonArrayList); i++) {
        Button_draw(&buttonArrayList[i]);
    }
    
    EndMode2D();
    EndDrawing();
}

void Menu_unload() {
    arrfree(buttonArrayList);
}

void switchToDotsScreen() {
    changeScreen(DOTS_SCREEN);
}

void switchToShaderScreen() {
    changeScreen(SHADER_SCREEN);
}

void switchToMingkwaiScreen() {
    changeScreen(MINGKWAI_SCREEN);
}
