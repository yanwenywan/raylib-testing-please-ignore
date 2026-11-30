#include "mingkwai.h"
#include "constants.h"
#include "cursor.h"
#include "global.h"
#include "loader.h"
#include "mingkwai/font.h"
#include "mingui.h"
#include "mingutils.h"
#include "page.h"
#include "raylib.h"
#include "stb_ds.h"
#include "util.h"

void setEntryFromBuffer();

static MingkwaiState state = {0};

Screen mingkwaiScreen = {
    &ming_init,
    &ming_update,
    &ming_draw,
    &ming_unload,
    false
};


void ming_init() {
    loadDictionary(ASSETS "data/mingkwai.tsv");
    loadTypewriterFont(ASSETS "data/kinghwa.ttf");
    
    state.cursor = (Cursor){pageStartLoc(), true};
    state.lockedOnCursor = true;
    state.camera = (Camera2D){
        {0, 0},
        {0, 0},
        0.0f,
        calculateScreenZoom(DEFAULT_WORLD_W, DEFAULT_WORLD_H)
    };
    
    state.openPage = (Page){};
    state.focusedEntry = nullptr;

    state.typeFont = LoadFontEx(ASSETS "data/kinghwa.ttf", FONT_SIZE, NULL, 65536);

    centreCameraOnCursor(&state.camera, &state.cursor);

    mingUi_init();
}

void ming_update([[maybe_unused]] float dt) {
    // TODO: esc may be used later, this is temporary
    if (IsKeyDown(KEY_LEFT_SHIFT) && IsKeyPressed(KEY_ESCAPE)) {
        changeScreen(MENU_SCREEN);
    }
    
    if (!mingkwaiScreen.loaded) return;

    Page* page = &state.openPage;

    setEntryFromBuffer();

    updateCursor(&state.cursor);
    
    if (state.lockedOnCursor) {
        centreCameraOnCursor(&state.camera, &state.cursor);
    }

    if (IsKeyPressed(KEY_D)) {  // TODO: TEMP
        Glyph g = {
            state.cursor.loc,
            SKEW_NONE,
            "試"
        };
        arrput(page->glyphList, g);
        moveCursor(&state.cursor);
    }
    
    mingUi_update(&state);
}

void ming_draw() {
    if (!mingkwaiScreen.loaded) return;
    
    BeginDrawing();
        ClearBackground(DARKGRAY);
    
        BeginMode2D(state.camera);
            DrawRectangleRec(pageBox, WHITE);
    
            drawCursor(&state.cursor);

            for (int i = 0; i < arrlen(state.openPage.glyphList); i++) {
                Glyph g = state.openPage.glyphList[i];
                drawTypewriterGlyph(g, FONT_SIZE, 0, BLACK);
            }
        EndMode2D();

        mingUi_draw(&state);
    EndDrawing();
}

void ming_unload() {
    mingUi_unload();
    
    arrfree(state.openPage.glyphList);
    state = (MingkwaiState){0};
    
    unloadDictionary();
    unloadTypewriterFont();
}


/** Retrieves the entry from the chars in the buffer - returns null if invalid */
void setEntryFromBuffer() {
    // it seems mingkwai.atelier-anchor defaults to 亻 and nothing
    char top = state.keyBuffer[0] == 0 ? 'y' : state.keyBuffer[0];
    char bottom = state.keyBuffer[1];
    state.focusedEntry = searchDictionary(top, bottom);
}
