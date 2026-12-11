#include "mingkwai.h"
#include "constants.h"
#include "cursor.h"
#include "global.h"
#include "dictionary.h"
#include "font.h"
#include "mingkwai/filemanager.h"
#include "mingui.h"
#include "mingutils.h"
#include "nfd.h"
#include "page.h"
#include "raylib.h"
#include "raymath.h"
#include "stb_ds.h"
#include "util.h"
#include <stdlib.h>

const Entry* getEntryFromBuffer();
void writeGlyph(int idx);
void handleKeyInput();
void handleFileOpKeyInput();
void handleMouseInput();
char getLetterPressed();
int getNumberPressed();
void eraseAtCursor();

static MingkwaiState state = {0};

Screen mingkwaiScreen = {
    &ming_init,
    &ming_update,
    &ming_draw,
    &ming_unload,
    false
};

static int* deletesList;  // arraylist used for eraseAtCursor;

void ming_init() {
    deletesList = nullptr;
    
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
    state.lastMousePosScreen = GetMousePosition();
    
    state.openPage = (Page){};
    state.focusedEntry = nullptr;
    state.focusedKey = 0;

    state.typeFont = LoadFontEx(ASSETS "data/kinghwa.ttf", FONT_SIZE, NULL, 65536);

    centreCameraOnCursor(&state.camera, &state.cursor);

    mingUi_init();
}

void ming_update(float dt) {
    // TODO: esc may be used later, this is temporary
    if (IsKeyDown(KEY_LEFT_SHIFT) && IsKeyPressed(KEY_ESCAPE)) {
        changeScreen(MENU_SCREEN);
    }
    
    if (!mingkwaiScreen.loaded) return;

    

    if (state.isDialogShowing) return;

    state.focusedEntry = getEntryFromBuffer();

    updateCursor(&state.cursor);
    
    if (state.lockedOnCursor) {
        centreCameraOnCursor(&state.camera, &state.cursor);
    }

    handleMouseInput();
    handleFileOpKeyInput();
    handleKeyInput();
    mingUi_update(&state, dt);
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
    
    arrfree(deletesList);
    freePage(state.openPage);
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
    Glyph glyph = { state.cursor.loc, character.skew, character.glyph, false };
    arrput(state.openPage.glyphList, glyph);

    ming_clearBuffer();
}

void handleMouseInput() {
    Vector2 mousePos = GetMousePosition();
    bool mouseOverUi = (mousePos.y / (float)GetScreenHeight()) >= 0.5f;

    // handle zooming
    float scroll = GetMouseWheelMove();
    if (scroll > 0 && !mouseOverUi) {
        state.camera.zoom *= ZOOM_FACTOR;
    }
    else if (scroll < 0 && !mouseOverUi) {
        state.camera.zoom /= ZOOM_FACTOR;
    }

    // handle panning
    if (state.isPanning && IsMouseButtonDown(MOUSE_LEFT_BUTTON)) {
        Vector2 mouseDiff = Vector2Subtract(mousePos, state.lastMousePosScreen);
        state.camera.offset = Vector2Add(state.camera.offset, mouseDiff);
        state.lastMousePosScreen = mousePos;
    }

    if (mouseOverUi) {
        // mouse is in the lower half of the screen which is where the UI is
        // do not process
        return;
    }
    if (!state.isPanning && IsMouseButtonDown(MOUSE_LEFT_BUTTON)) {
        state.isPanning = true;
        state.lockedOnCursor = false;
        state.lastMousePosScreen = mousePos;
    }
    else if (!IsMouseButtonDown(MOUSE_LEFT_BUTTON)) {
        state.isPanning = false;
    }
}

void handleFileOpKeyInput() {
    bool ctrling = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);
    bool supering = IsKeyDown(KEY_LEFT_SUPER) || IsKeyDown(KEY_RIGHT_SUPER);
    bool isActive = ctrling || supering;
    bool shifting = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);

    if (isActive && shifting && IsKeyPressed(KEY_S)) {
        nfdresult_t res = pageSaveAs(&state.openPage);
        if (res == NFD_ERROR) {
            TraceLog(LOG_ERROR, "Failed to save as page file");
            mingUi_notify(MINGUI_POPUP_SAVE_FAILED);
        } else if (res == NFD_OKAY) {
            mingUi_notify(MINGUI_POPUP_SAVED);
        }
    }
    else if (isActive && IsKeyPressed(KEY_S)) {
        if (state.openPage.savePath == nullptr) {
            nfdresult_t res = pageSaveAs(&state.openPage);
            if (res == NFD_ERROR) {
                TraceLog(LOG_ERROR, "Failed to save as page file");
                mingUi_notify(MINGUI_POPUP_SAVE_FAILED);
            } else if (res == NFD_OKAY) {
                mingUi_notify(MINGUI_POPUP_SAVED);
            }
        } else {
            bool res = pageSave(&state.openPage);
            if (!res) {
                TraceLog(LOG_ERROR, "Failed to save page file");
                mingUi_notify(MINGUI_POPUP_SAVE_FAILED);
            } else {
                mingUi_notify(MINGUI_POPUP_SAVED);
            }
        }
    }
    else if (isActive && IsKeyPressed(KEY_O)) {
        nfdresult_t result;
        Page page = pageLoadDialog(&result);
        if (result == NFD_ERROR) {
            TraceLog(LOG_ERROR, "Failed to load page file");
            mingUi_notify(MINGUI_POPUP_OPEN_FAILED);
        } else {
            freePage(state.openPage);
            state.openPage = page;
            TraceLog(LOG_INFO, "Page loaded!");
            // TODO: do we need a popup? i dont think so since the user can see
        }
    }
    else if (isActive && IsKeyPressed(KEY_E)) {
        nfdresult_t result = pageExportDialog(&state.openPage);
        if (result == NFD_ERROR) {
            TraceLog(LOG_ERROR, "Failed to export page to image");
            mingUi_notify(MINGUI_POPUP_EXPORT_FAILED);
        } else if (result == NFD_OKAY) {
            TraceLog(LOG_INFO, "Successfully exported page");
            mingUi_notify(MINGUI_POPUP_EXPORTED);
        }
    }
    else if (isActive && IsKeyPressed(KEY_N)) {
        freePage(state.openPage);
        state.openPage = (Page){};
    }
}

void handleKeyInput() {
    if (IsKeyPressed(KEY_ESCAPE)) {
        ming_clearBuffer();
    }
    if (IsKeyPressed(KEY_TAB)) {
        state.lockedOnCursor = true;
    }
    if (IsKeyPressed(KEY_DELETE)) {
        eraseAtCursor();
    }
    bool ctrling = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);
    bool supering = IsKeyDown(KEY_LEFT_SUPER) || IsKeyDown(KEY_RIGHT_SUPER);
    bool isActive = ctrling || supering;
    if (isActive) return;  // if file operations are happening
    
    char c = getLetterPressed();

    state.focusInverted = IsKeyDown(KEY_LEFT_ALT) || IsKeyDown(KEY_RIGHT_ALT);
    bool isTopFocused = (state.focusedKey == 0) != state.focusInverted;  // !=: xor

    if (isTopFocused) {
        if (topCharToIndex(c) != -1) {
            ming_keyPressed(c, KTOP);
        }
    } else {
        if (bottomCharToIndex(c) != -1)  {
            ming_keyPressed(c, KBOTTOM);
        }
    }

    int n = getNumberPressed();
    if (n != 0) {
        ming_selectorPressed(n);
    }
}

/**
 * Manually gets the letter pressed on the keyboard, returns zero if none is
 */
char getLetterPressed() {
    bool shift = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
    for (int key = KEY_A; key <= KEY_Z; key++) {
        if (IsKeyPressed(key)) {
            return shift ? (char)key : (char)(key + 32);
        }
    }
    return 0;
}

/** Gets the number key pressed between 1 and 8, or zero if none */
int getNumberPressed() {
    for (int key = KEY_ONE; key <= KEY_EIGHT; key++) {
        if (IsKeyPressed(key)) {
            return key - KEY_ONE + 1;
        }
    }
    return 0;
}

/** 
 * Deletes any characters under the cursor (hitbox is 1/3 of the cursor,
 * centred around the middle)
 */
void eraseAtCursor() {
    arrclear(deletesList);
    
    Rectangle deletionRect = {
        state.cursor.loc.x + (float)FONT_SIZE / 3,
        state.cursor.loc.y + (float)FONT_SIZE / 3,
        (float)FONT_SIZE / 3,
        (float)FONT_SIZE / 3
    };

    for (int i = 0; i < arrlen(state.openPage.glyphList); i++) {
        Glyph glyph = state.openPage.glyphList[i];
        Rectangle glyphRect = { glyph.pos.x, glyph.pos.y, FONT_SIZE, FONT_SIZE };
        if (CheckCollisionRecs(deletionRect, glyphRect)) {
            arrpush(deletesList, i);
        }
    }

    // reverse order using swapping delete for most efficiency
    // glyph list is not ordered anyway
    for (int i = arrlen(deletesList)-1; i >= 0; i--) {
        if (state.openPage.glyphList[deletesList[i]].ownedChar) {
            free((char*)state.openPage.glyphList[deletesList[i]].glyph);
        }
        arrdelswap(state.openPage.glyphList, deletesList[i]);
    }
}
