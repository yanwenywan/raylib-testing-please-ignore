#include "mingkwai.h"
#include "constants.h"
#include "global.h"
#include "raylib.h"
#include "structs.h"
#include "util.h"
#include "stb_ds.h"
#include <math.h>

typedef struct s_cursor {
    Vector2 loc;
    bool typeable;
} Cursor;

typedef struct s_state {
    Cursor cursor;
    bool lockedOnCursor;
    Camera2D camera;
    Page openPage;
} State;
State state = {0};

void centreOnCursor();
void updateCursor();
void handleLineWrapMovements(int vertDistance, int horizDistance);
void drawCursor();


// starting world width and height in pt (world coords) - no plan to dynamic
// scale
static const int startingWorldW = 320;
static const int startingWorldH = 200;
static const Rectangle pageBox = {0, 0, PAGEWIDTH, PAGEHEIGHT};
static const Vector2 pageStart = {
    (float) PAGEWIDTH - MARGIN - FONT_SIZE, 
    (float) MARGIN
};  // line 1 col 1 of page

Screen mingkwaiScreen = {
    &ming_init,
    &ming_update,
    &ming_draw,
    &ming_unload,
    false
};


void ming_init() {
    state.cursor = (Cursor){pageStart, true};
    state.lockedOnCursor = true;
    state.camera = (Camera2D){
        {0, 0},
        {0, 0},
        0.0f,
        calculateScreenZoom(startingWorldW, startingWorldH)
    };
    state.openPage = (Page){};

    centreOnCursor();
}

void ming_update([[maybe_unused]] float dt) {
    // TODO: esc may be used later, this is temporary
    if (IsKeyDown(KEY_LEFT_SHIFT) && IsKeyPressed(KEY_ESCAPE)) {
        changeScreen(MENU_SCREEN);
    }
    if (IsWindowResized() && state.lockedOnCursor) {
        centreOnCursor();  // no dynamic scaling!
    }
    if (!mingkwaiScreen.loaded) return;

    updateCursor();
    
    if (state.lockedOnCursor) {
        centreOnCursor();
    }
}

void ming_draw() {
    if (!mingkwaiScreen.loaded) return;
    
    BeginDrawing();
        ClearBackground(DARKGRAY);
    
        BeginMode2D(state.camera);
            DrawRectangleRec(pageBox, WHITE);
    
            drawCursor();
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


void centreOnCursor() {
    state.camera.target = state.cursor.loc;
    state.camera.target.x += (float) FONT_SIZE / 2;
    state.camera.target.y += (float) FONT_SIZE / 2;

    state.camera.offset = (Vector2){ GetRenderWidth()/2.0f, GetRenderHeight()/2.0f };
}

void updateCursor() {
    int vertDistance = FONT_SIZE + LETTER_SPACING;
    int horizDistance = FONT_SIZE + LINE_SPACING;

    if (IsKeyPressed(KEY_UP) || IsKeyPressedRepeat(KEY_UP)) {
        state.cursor.loc.y -= vertDistance;
    }
    if (IsKeyPressed(KEY_DOWN) || IsKeyPressedRepeat(KEY_DOWN)) {
        state.cursor.loc.y += vertDistance;
    }
    if (IsKeyPressed(KEY_LEFT) || IsKeyPressedRepeat(KEY_LEFT)) {
        state.cursor.loc.x -= horizDistance;
    }
    if (IsKeyPressed(KEY_RIGHT) || IsKeyPressedRepeat(KEY_RIGHT)) {
        state.cursor.loc.x += horizDistance;
    }

    handleLineWrapMovements(vertDistance, horizDistance);

    Rectangle cursorBox = rectFromVecVec(
        state.cursor.loc, (Vector2){ FONT_SIZE, FONT_SIZE });
    state.cursor.typeable = checkRectInRect(cursorBox, pageBox);
}

/** Handles backspace and enter */
void handleLineWrapMovements(int vertDistance, int horizDistance) {
    bool atTopOfPage = state.cursor.loc.y <= pageStart.y;
    bool atRightOfPage = state.cursor.loc.x >= pageStart.x;
    float pageEndPos = MARGIN + floorf(
        (float)(PAGEHEIGHT - 2*MARGIN - FONT_SIZE) / (FONT_SIZE + LETTER_SPACING)
    ) * (FONT_SIZE + LETTER_SPACING);  // basically the last y pos on-grid and in-margin
    
    if (IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) {
        if (atTopOfPage && atRightOfPage) return;

        if (atTopOfPage) {
            state.cursor.loc.y = pageEndPos;
            state.cursor.loc.x += horizDistance;
        }
        else {
            state.cursor.loc.y -= vertDistance;
        }
    }
    else if (IsKeyPressed(KEY_ENTER) || IsKeyPressedRepeat(KEY_ENTER)) {
        // no left margin per se but we cannot enter off the page
        // or to the edge of the page either
        if (state.cursor.loc.x - horizDistance <= 0) return;

        state.cursor.loc.y = pageStart.y;
        state.cursor.loc.x -= horizDistance;
    }
}

void drawCursor() {
    Color color = state.cursor.typeable ? RED : LIGHTGRAY;
    DrawRectangleLinesEx(
        rectFromVecVec(state.cursor.loc, (Vector2){FONT_SIZE, FONT_SIZE}), 
        1.0f, color
    );
}
