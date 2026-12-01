#include "mingkwai.h"
#include "constants.h"
#include "cursor.h"
#include "global.h"
#include "loader.h"
#include "mingkwai/font.h"
#include "mingkwai/keyboard.h"
#include "mingui.h"
#include "mingutils.h"
#include "page.h"
#include "raylib.h"
#include "stb_ds.h"
#include "util.h"

const Entry* getEntryFromBuffer();
void writeGlyph(int idx);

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
    state.focusedKey = 0;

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

    state.focusedEntry = getEntryFromBuffer();

    updateCursor(&state.cursor);
    
    if (state.lockedOnCursor) {
        centreCameraOnCursor(&state.camera, &state.cursor);
    }

    handleKeyInput(&state);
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

void ming_keyPressed(char key, MingkwaiKeySection section) {
    state.keyBuffer[section] = key;
    if (section == KTOP && state.focusedKey == 0) {
        state.focusedKey = 1;
    }
}

void ming_selectorPressed(int index) {
    if (index < 1 || index > 8 
            || state.focusedEntry->slot[index-1].glyph == nullptr) {
        return;
    }
    if (!state.cursor.typeable) {
        return;
    }

    writeGlyph(index - 1);

    moveCursor(&state.cursor);
}

void ming_clearBuffer() {
    state.keyBuffer[0] = 0;
    state.keyBuffer[1] = 0;
    state.focusedKey = 0;
}

// ===============================

/** Retrieves the entry from the chars in the buffer - returns null if invalid */
const Entry* getEntryFromBuffer() {
    // it seems mingkwai.atelier-anchor defaults to 亻 and nothing
    char top = state.keyBuffer[0] == 0 ? 'y' : state.keyBuffer[0];
    char bottom = state.keyBuffer[1];
    return searchDictionary(top, bottom);
}

/** 
 * Called by the selectorPressed to create a glyph object on the page.
 * - does not check idx for bounds
 * - does not check a glyph exists at idx of the focused entry (check beforehand)
 * Will then move the cursor down, and clear the key buffer
 */
void writeGlyph(int idx) {
    Character character = state.focusedEntry->slot[idx];
    Glyph glyph = { state.cursor.loc, character.skew, character.glyph };
    arrput(state.openPage.glyphList, glyph);

    ming_clearBuffer();
}
