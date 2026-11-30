#include "mingkwai.h"
#include "constants.h"
#include "cursor.h"
#include "global.h"
#include "mingkwai/loader.h"
#include "mingutils.h"
#include "page.h"
#include "raylib.h"
#include "stb_ds.h"
#include "util.h"

static MingkwaiState state = {0};

static MingkwaiUi uiState = {0};

Screen mingkwaiScreen = {
    &ming_init,
    &ming_update,
    &ming_draw,
    &ming_unload,
    false
};


void ming_init() {
    loadDictionary(ASSETS "data/mingkwai.tsv");
    
    state.cursor = (Cursor){pageStartLoc(), true};
    state.lockedOnCursor = true;
    state.camera = (Camera2D){
        {0, 0},
        {0, 0},
        0.0f,
        calculateScreenZoom(DEFAULT_WORLD_W, DEFAULT_WORLD_H)
    };
    state.openPage = (Page){};

    centreCameraOnCursor(&state.camera, &state.cursor);

    uiState.camera = initialiseScaledCamera(UI_SCALE_W, UI_SCALE_H);
}

void ming_update([[maybe_unused]] float dt) {
    // TODO: esc may be used later, this is temporary
    if (IsKeyDown(KEY_LEFT_SHIFT) && IsKeyPressed(KEY_ESCAPE)) {
        changeScreen(MENU_SCREEN);
    }
    if (IsWindowResized()) {
        uiState.camera.zoom = calculateScreenZoom(UI_SCALE_W, UI_SCALE_H);
    }
    
    if (!mingkwaiScreen.loaded) return;

    updateCursor(&state.cursor);
    
    if (state.lockedOnCursor) {
        centreCameraOnCursor(&state.camera, &state.cursor);
    }
}

void ming_draw() {
    if (!mingkwaiScreen.loaded) return;
    
    BeginDrawing();
        ClearBackground(DARKGRAY);
    
        BeginMode2D(state.camera);
            DrawRectangleRec(pageBox, WHITE);
    
            drawCursor(&state.cursor);
        EndMode2D();

        BeginMode2D(uiState.camera);
            const char* stateInfo = TextFormat(
                "Cursor: (%d, %d)\n"
                "Locked: %d",
                (int)state.cursor.loc.x, (int)state.cursor.loc.y,
                state.lockedOnCursor
            );
            DrawText(stateInfo, 10, 10, 18, GREEN);
        EndMode2D();
    EndDrawing();
}

void ming_unload() {
    unloadDictionary();
    arrfree(state.openPage.glyphList);
    state = (MingkwaiState){0};
    uiState = (MingkwaiUi){0};
}

