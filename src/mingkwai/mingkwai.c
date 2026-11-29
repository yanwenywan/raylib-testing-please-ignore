#include "mingkwai.h"
#include "constants.h"
#include "cursor.h"
#include "global.h"
#include "mingutils.h"
#include "page.h"
#include "raylib.h"
#include "stb_ds.h"
#include "util.h"

typedef struct s_state {
    Cursor cursor;
    bool lockedOnCursor;
    Camera2D camera;
    Page openPage;
} State;
State state = {0};

// starting world width and height in pt (world coords) - no plan to dynamic
// scale
static const int startingWorldW = 320;
static const int startingWorldH = 200;

Screen mingkwaiScreen = {
    &ming_init,
    &ming_update,
    &ming_draw,
    &ming_unload,
    false
};


void ming_init() {
    state.cursor = (Cursor){pageStartLoc(), true};
    state.lockedOnCursor = true;
    state.camera = (Camera2D){
        {0, 0},
        {0, 0},
        0.0f,
        calculateScreenZoom(startingWorldW, startingWorldH)
    };
    state.openPage = (Page){};

    centreCameraOnCursor(&state.camera, &state.cursor);
}

void ming_update([[maybe_unused]] float dt) {
    // TODO: esc may be used later, this is temporary
    if (IsKeyDown(KEY_LEFT_SHIFT) && IsKeyPressed(KEY_ESCAPE)) {
        changeScreen(MENU_SCREEN);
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

        const char* stateInfo = TextFormat(
            "Cursor: (%d, %d)\n"
            "Locked: %d",
            (int)state.cursor.loc.x, (int)state.cursor.loc.y,
            state.lockedOnCursor
        );
        DrawText(stateInfo, 10, 10, 18, GREEN);
    EndDrawing();
}

void ming_unload() {
    arrfree(state.openPage.glyphList);
    state = (State){0};
}

