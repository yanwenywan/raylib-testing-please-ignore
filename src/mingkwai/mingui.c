#include "mingui.h"
#include "components/popups.h"
#include "constants.h"
#include "mingkwai/font.h"
#include "mingkwai/dictionary.h"
#include "mingkwai/mingkwai.h"
#include "mingkwai/page.h"
#include "mingkwai/texture.h"
#include "raylib.h"
#include "util.h"
#include "components/button.h"
#include <math.h>
#include <string.h>

#define VIEWFINDER_SPACING 80
#define VIEWFINDER_HEIGHT 140
#define KEY_SIZE 56
#define KEY_GAP 6
#define KEY_GROUP_GAP 20

#define VIEWFINDER_COLOR 0xe3d19dff  // beige-ish

static const char* topKeyRows[] = { "QqwertyuiopP", "AasdfghjklLK", "XZzxcvbnmMNB" };
static const char* bottomKeyRows[] = { "WQqwertyuiopPO", "SAasdfghjklLKJ" };
static const char* numberKeyRows = "87651234";

typedef struct {
    Rectangle rect;
    char value;
    ButtonState state;
    AtlasTexture texture;
} Key;

void initPopups();

void drawViewfinder(const Entry* entry);
void drawKeyBuffer(const MingkwaiState* state);

void updateKeyboard(Key* keys, const int numKeys, MingkwaiKeySection topOrBottom);
void updateOptionKeys();
void drawKeyboard(Key* keys, const int numKeys);
void initKeyboard();
void placeKeyRow(Key* keys, const char* values, float rowY);
void setKeyTextures();


static Camera2D uiCamera;
static TextureAtlas keyTextures;
static Key topKeys[TOP_KEYS];
static Key bottomKeys[BOTTOM_KEYS-1];
static Key optionKeys[OPTIONS_COUNT];
static Popup savedPopup;
static Popup exportedPopup;
static Popup saveFailedPopup;
static Popup openFailedPopup;
static Popup exportFailedPopup;
// for easier drawing / updating
static Popup* popups[5] = {
    &savedPopup, &exportedPopup, &saveFailedPopup, &openFailedPopup,
    &exportFailedPopup
};


void mingUi_init() {
    uiCamera = initialiseScaledCamera(UI_SCALE_W, UI_SCALE_H);
    keyTextures = loadTextureAtlas(ASSETS "textures/mingkwai-keys.png", 
        64, 64);
    initKeyboard();
    initPopups();
}

void mingUi_update([[maybe_unused]] MingkwaiState* state, float dt) {
    if (IsWindowResized()) {
        uiCamera.zoom = calculateScreenZoomMin(UI_SCALE_W, UI_SCALE_H);
        uiCamera.offset = calculteScreenResizeOffset(UI_SCALE_W, UI_SCALE_H);
    }

    updateKeyboard(topKeys, TOP_KEYS, KTOP);
    updateKeyboard(bottomKeys, BOTTOM_KEYS-1, KBOTTOM);
    updateOptionKeys();

    for (int i = 0; i < 5; i++) {
        Popup_update(popups[i], dt);
    }
}

void mingUi_draw(MingkwaiState* state) {
    BeginMode2D(uiCamera); 
    
    BeginBlendMode(BLEND_ALPHA);
    // draw off the screen so on resize with different aspect ratio it looks ok
    DrawRectangle(0 - 1000, UI_SCALE_H/2, UI_SCALE_W + 2000, UI_SCALE_H/2 + 1000,  
        GetColor(0x2e2e2e80));
    EndBlendMode();

    drawKeyboard(topKeys, TOP_KEYS);
    drawKeyboard(bottomKeys, BOTTOM_KEYS);
    drawKeyboard(optionKeys, OPTIONS_COUNT);
    drawViewfinder(state->focusedEntry);
    drawKeyBuffer(state);

    if (!state->lockedOnCursor) {
        DrawText("Free pan. Press [Tab] to lock back on", 
            5, UI_SCALE_H / 2 - 25, 20, BLACK);
    }

    for (int i = 0; i < 5; i++) {
        Popup_draw(popups[i]);
    }
    
    Vector2 mouse = GetScreenToWorld2D(GetMousePosition(), uiCamera);
    const char* stateInfo = TextFormat(
        "Mouse on UI: (%.0f, %.0f)\n"
        "Cursor: (%d, %d)\n"
        "Locked: %d\n"
        "Focused entry: %X\n"
        "popup: ts: %.2f, total: %.1f, fade:%.1f, fadefac: %.2f",
        mouse.x, mouse.y,
        (int)state->cursor.loc.x, (int)state->cursor.loc.y,
        state->lockedOnCursor,
        state->focusedEntry,
        exportedPopup._timeShowing, exportedPopup.expiryTime, exportedPopup.fadeTime, fminf(1, exportedPopup._timeShowing / exportedPopup.fadeTime)
    );
    DrawText(stateInfo, 10, 10, 18, GREEN);

    EndMode2D();
}

void mingUi_unload() {
    unloadTextureAtlas(keyTextures);
}

// =========================================

void mingUi_notify(MingUiEvent event) {
    switch (event) {
        case MINGUI_POPUP_SAVED:
            Popup_popup(&savedPopup); break;
        case MINGUI_POPUP_EXPORTED:
            Popup_popup(&exportedPopup); break;
        case MINGUI_POPUP_SAVE_FAILED:
            Popup_popup(&saveFailedPopup); break;
        case MINGUI_POPUP_OPEN_FAILED:
            Popup_popup(&openFailedPopup); break;
        case MINGUI_POPUP_EXPORT_FAILED:
            Popup_popup(&exportFailedPopup); break;
    }
}

// =========================================

/*
 * x: 870-1590 full space; 500 width 870+110 = 980
 * y: 442-500 full space; 455-485
 */
void initPopups() {
    Rectangle popupArea = { 980, 455, 500, 30 };
    savedPopup = Popup_new(popupArea, 
        "File saved to disk", 20, 
        GREEN, LIME, BLACK, 3, 1);
    exportedPopup = Popup_new(popupArea, 
        "File exported to image", 20, 
        BLUE, SKYBLUE, BLACK, 3, 1);
    saveFailedPopup = Popup_new(popupArea, 
        "ERROR: failed to save file, try again", 20, 
        RED, PINK, BLACK, 3, 1);
    openFailedPopup = Popup_new(popupArea, 
        "ERROR: failed to open file, check file is not corrupt and try again", 20, 
        RED, PINK, BLACK, 3, 1);
    exportFailedPopup = Popup_new(popupArea, 
        "ERROR: failed to export file, try again", 20, 
        RED, PINK, BLACK, 3, 1);
}

void drawViewfinder(const Entry* entry) {
    // background box for the viewfinder - i imagine there will be graphics
    // someday, so these are programmer textures for now
    const int bgWidth = KEY_SIZE * 2 + KEY_GAP;
    Rectangle backgroundBoxRect = {
        (float)UI_SCALE_W/2 - (float)bgWidth/2,
        (float)UI_SCALE_H / 2 - (VIEWFINDER_HEIGHT - VIEWFINDER_SPACING),
        bgWidth,
        VIEWFINDER_HEIGHT
    };
    DrawRectangleRec(backgroundBoxRect, DARKGRAY);

    // viewfinder box itself
    const int viewfinderW = KEY_SIZE + KEY_GAP;
    const int viewfinderH = backgroundBoxRect.height - 2*KEY_GAP;
    const Color viewfinderCol = GetColor(VIEWFINDER_COLOR);  
    Rectangle viewfinderRect = {
        backgroundBoxRect.x + (backgroundBoxRect.width - viewfinderW) / 2,
        backgroundBoxRect.y + KEY_GAP,
        viewfinderW,
        viewfinderH
    };
    DrawRectangleRec(viewfinderRect, viewfinderCol);

    if (entry == nullptr) return;

    /* Characters go
     * 5 1
     * 6 2
     * 7 3
     * 8 4
     * (gap)
     */
    const int letterGap = 4;
    const int letterSize = (viewfinderRect.width - 4*letterGap) / 2;
    const int leftLetterPos = viewfinderRect.x + letterGap;
    const int rightLetterPos = viewfinderRect.x + letterSize + 3*letterGap;
    for (int row = 0; row < 4; row++) {
        const Character* left = &entry->slot[4+row];
        const Character* right = &entry->slot[row];
        int yPos = viewfinderRect.y + letterGap + row*(letterSize + letterGap);

        // draw glyphs
        if (left->glyph != nullptr) {
            Glyph leftGlyph = {(Vector2){leftLetterPos, yPos}, 
                left->skew, left->glyph, false};
            drawTypewriterGlyph(leftGlyph, letterSize, 0, BLACK);
        }

        if (right->glyph != nullptr) {
            Glyph rightGlyph = {(Vector2){rightLetterPos, yPos}, 
                right->skew, right->glyph, false};
            drawTypewriterGlyph(rightGlyph, letterSize, 0, BLACK);
        }

        // draw number labels
        const char* rightNum = TextFormat("%d", row+1);
        const char* leftNum = TextFormat("%d", 4+row+1);
        DrawText(rightNum,  rightLetterPos + letterSize + 2 * letterGap, yPos, 
            letterSize/2, WHITE);
        DrawText(leftNum,  leftLetterPos - 2 * letterGap - letterSize/2, yPos, 
            letterSize/2, WHITE);
    }
}

void drawKeyBuffer(const MingkwaiState* state) { 
    // I love hard-coding UI values
    const Vector2 backgroundBoxPos = {900, (float)UI_SCALE_H / 2 + KEY_GROUP_GAP}; 
    const int backgroundHeight = 66;
    const int padding = 8;
    const int boxHeight = backgroundHeight - 2*padding;

    // background box
    DrawRectangle(backgroundBoxPos.x, backgroundBoxPos.y, 
        2*boxHeight + 3*padding, backgroundHeight, DARKGRAY);
    // viewfinder boxes
    Rectangle k1Rect = {
        backgroundBoxPos.x + padding, backgroundBoxPos.y + padding,
        boxHeight, boxHeight
    };
    Rectangle k2Rect = {
        backgroundBoxPos.x + padding + boxHeight + padding,
        backgroundBoxPos.y + padding,
        boxHeight, boxHeight
    };
    
    DrawRectangleRec(k1Rect, GetColor(VIEWFINDER_COLOR));
    DrawRectangleRec(k2Rect, GetColor(VIEWFINDER_COLOR));

    char text[2] = {0};  // buffer to store the one character
    text[0] = state->keyBuffer[0];
    if (text[0] != 0) {
        drawTypewriterText(text, (Vector2){k1Rect.x + padding, k1Rect.y + padding}, 
            boxHeight - 2*padding, 0, BLACK);
    }
    text[0] = state->keyBuffer[1];
    if (text[0] != 0) {
        drawTypewriterText(text, (Vector2){k2Rect.x + padding, k2Rect.y + padding}, 
            boxHeight - 2*padding, 0, BLACK);
    }

    bool topFocused = (state->focusedKey == 0) != state->focusInverted;

    if (topFocused) {
        DrawRectangleLinesEx(k1Rect, 3, RED);
    } else {
        DrawRectangleLinesEx(k2Rect, 3, RED);
    }
}

// ==private================================

void updateKeyboard(Key* keys, const int numKeys, MingkwaiKeySection topOrBottom) {
    Vector2 mouse = GetScreenToWorld2D(GetMousePosition(), uiCamera);
    int button = MOUSE_BUTTON_LEFT;
    for (int i = 0; i < numKeys; i++) {
        bool colliding = CheckCollisionPointRec(mouse, keys[i].rect);

        if (IsMouseButtonUp(button)) {
            keys[i].state = colliding ? B_HOVER : B_NONE;
        }
        else if (IsMouseButtonDown(button) && colliding) {
            keys[i].state = B_PRESSED;
        }

        if (IsMouseButtonReleased(button) && colliding) {
            ming_keyPressed(keys[i].value, topOrBottom);
        }
    }
}

void updateOptionKeys() {
    Vector2 mouse = GetScreenToWorld2D(GetMousePosition(), uiCamera);
    int button = MOUSE_BUTTON_LEFT;
    for (int i = 0; i < OPTIONS_COUNT; i++) {
        bool colliding = CheckCollisionPointRec(mouse, optionKeys[i].rect);

        if (IsMouseButtonUp(button)) {
            optionKeys[i].state = colliding ? B_HOVER : B_NONE;
        }
        else if (IsMouseButtonDown(button) && colliding) {
            optionKeys[i].state = B_PRESSED;
        }

        if (IsMouseButtonReleased(button) && colliding) {
            ming_selectorPressed(optionKeys[i].value - '0');
        }
    }
}

void drawKeyboard(Key* keys, const int numKeys) {
    // Color tint;
    // char keyLabel[2] = {0, 0};
    for (int i = 0; i < numKeys; i++) {
        switch (keys[i].state) {
            case B_NONE:
                drawAtlasTexture(keys[i].texture, keys[i].rect, 
                    (Vector2){0, 0}, 0, WHITE);
                break;
            case B_HOVER:
                drawAtlasTexture(keys[i].texture, keys[i].rect, 
                    (Vector2){0, 0}, 0, WHITE);
                
                BeginBlendMode(BLEND_ADDITIVE);
                drawAtlasTexture(keys[i].texture, keys[i].rect, 
                    (Vector2){0, 0}, 0, Fade(WHITE, 0.2f));
                EndBlendMode();
                break;
            case B_PRESSED:
                drawAtlasTexture(keys[i].texture, keys[i].rect, 
                    (Vector2){0, 0}, 0, LIGHTGRAY);
        }
        
        // Rectangle rect = keys[i].rect;
        // keyLabel[0] = keys[i].value;
        // DrawRectangleRec(rect, tint);
        // DrawText(keyLabel, rect.x+4, rect.y+4, 24, 
        //     ColorIsEqual(LIGHTGRAY, baseColor) ? BLACK :WHITE);
    }
}

void initKeyboard() {
    const int topRowCount = 3;
    const int bottomRowCount = 2;
    const int numbersRowCount = 1;
    const int rowCount = topRowCount + bottomRowCount + numbersRowCount;
    const float keyboardHeight = rowCount * KEY_SIZE + 
        (rowCount - 2) * KEY_GAP + KEY_GROUP_GAP;
    const float halfHeight = UI_SCALE_H / 2.0f;

    float rowY = halfHeight + VIEWFINDER_SPACING + 
        (halfHeight - VIEWFINDER_SPACING - keyboardHeight) / 2.0f;

    for (int row = 0; row < topRowCount; row++) {
        placeKeyRow(&topKeys[row * 12], topKeyRows[row], rowY);
        rowY += KEY_SIZE + KEY_GAP;
    }

    rowY += KEY_GROUP_GAP - KEY_GAP;

    for (int row = 0; row < bottomRowCount; row++) {
        placeKeyRow(&bottomKeys[row * 14], bottomKeyRows[row], rowY);
        rowY += KEY_SIZE + KEY_GAP;
    }

    rowY += KEY_GROUP_GAP - KEY_GAP;

    placeKeyRow(optionKeys, numberKeyRows, rowY);

    setKeyTextures();
}

void placeKeyRow(Key* keys, const char* values, float rowY) {
    const int keyCount = (int)strlen(values);
    const float rowWidth = keyCount * KEY_SIZE + (keyCount - 1) * KEY_GAP;
    const float rowX = (UI_SCALE_W - rowWidth) / 2.0f;

    for (int column = 0; column < keyCount; column++) {
        keys[column].value = values[column];
        keys[column].rect = (Rectangle){
            rowX + column * (KEY_SIZE + KEY_GAP),
            rowY,
            KEY_SIZE,
            KEY_SIZE,
        };
        keys[column].state = B_NONE;
    }
}

/** initialise the atlas texture for each key */
void setKeyTextures() {
    for (int i = 0; i < TOP_KEYS; i++) {
        topKeys[i].texture = (AtlasTexture) { &keyTextures, i };
    }

    bottomKeys[0].texture = (AtlasTexture) { &keyTextures, 4*9 };
    for (int i = 1; i < BOTTOM_KEYS; i++) {
        bottomKeys[i].texture = (AtlasTexture) { &keyTextures, 5*9 - 1 + i };
    }

    for (int i = 0; i < OPTIONS_COUNT; i++) {
        optionKeys[i].texture = (AtlasTexture) { &keyTextures, 
            8*9 + (optionKeys[i].value - '1') };
    }
}
