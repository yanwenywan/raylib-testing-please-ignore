#include "mingkwai.h"
#include "constants.h"
#include "global.h"
#include "raylib.h"
#include "structs.h"

Screen mingkwaiScreen = {
    &ming_init,
    &ming_update,
    &ming_draw,
    &ming_unload,
    false
};



void ming_init() {
    // TODO
}

void ming_update([[maybe_unused]] float dt) {
    // TODO: esc may be used later, this is temporary
    if (IsKeyPressed(KEY_ESCAPE)) {
        changeScreen(MENU_SCREEN);
    }
    // TODO
}

void ming_draw() {
    BeginDrawing();
    ClearBackground(DARKGRAY);
    
    EndDrawing();
}

void ming_unload() {
    // TODO
}
