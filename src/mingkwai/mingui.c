#include "mingui.h"
#include "constants.h"
#include "raylib.h"
#include "util.h"
#include "components/button.h"
#include <string.h>

#define VIEWFINDER_HEIGHT 120
#define KEY_SIZE 64
#define KEY_GAP 8
#define KEY_GROUP_GAP 24

static const char* topKeyRows[] = { "QqwertyuiopP", "AasdfghjklLK", "XZzxcvbnmMNB" };
static const char* bottomKeyRows[] = { "WQqwertyuiopPO", "SAasdfghjklLKJ" };

typedef struct {
    Rectangle rect;
    char value;
    ButtonState state;
} Key;

typedef enum {
    K1 = 0,
    K2
} KeySelection;


void updateKeyboard(Key* keys, const int numKeys, KeySelection topOrBottom);
void drawKeyboard(Key* keys, const int numKeys, Color baseColor);
void initKeyboard();
void placeKeyRow(Key* keys, const char* values, float rowY);


static Camera2D uiCamera;
static Key topKeys[TOP_KEYS];
static Key bottomKeys[BOTTOM_KEYS-1];


void mingUi_init() {
    uiCamera = initialiseScaledCamera(UI_SCALE_W, UI_SCALE_H);
    initKeyboard();
}

void mingUi_update([[maybe_unused]] MingkwaiState *state) {
    if (IsWindowResized()) {
        uiCamera.zoom = calculateScreenZoomMin(UI_SCALE_W, UI_SCALE_H);
        uiCamera.offset = calculteScreenResizeOffset(UI_SCALE_W, UI_SCALE_H);
    }

    updateKeyboard(topKeys, TOP_KEYS, K1);
    updateKeyboard(bottomKeys, BOTTOM_KEYS, K2);
}

void mingUi_draw(MingkwaiState *state) {
    BeginMode2D(uiCamera);
    
    BeginBlendMode(BLEND_ALPHA);
    // draw off the screen so on resize with different aspect ratio it looks ok
    DrawRectangle(0 - 1000, UI_SCALE_H/2, UI_SCALE_W + 2000, UI_SCALE_H/2 + 1000,  
        GetColor(0x2e2e2e80));
    EndBlendMode();

    drawKeyboard(topKeys, TOP_KEYS, DARKBLUE);
    drawKeyboard(bottomKeys, BOTTOM_KEYS, DARKGREEN);

    const char* stateInfo = TextFormat(
        "Cursor: (%d, %d)\n"
        "Locked: %d",
        (int)state->cursor.loc.x, (int)state->cursor.loc.y,
        state->lockedOnCursor
    );
    DrawText(stateInfo, 10, 10, 18, GREEN);

    EndMode2D();
}

void mingUi_unload() {
    // nothing to do
}

void updateKeyboard(Key* keys, const int numKeys, KeySelection topOrBottom) {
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
            TraceLog(LOG_INFO, "Pressed: %c", keys[i].value);
        }
    }
}

void drawKeyboard(Key* keys, const int numKeys, Color baseColor) {
    Color color;
    char keyLabel[2] = {0, 0};
    for (int i = 0; i < numKeys; i++) {
        switch (keys[i].state) {
            case B_NONE:
                color = baseColor; break;
            case B_HOVER:
                color = ColorLerp(baseColor, WHITE, .2f); break;
            case B_PRESSED:
                color = ColorLerp(baseColor, BLACK, .4f); break;
        }
        
        Rectangle rect = keys[i].rect;
        keyLabel[0] = keys[i].value;
        DrawRectangleRec(rect, color);
        DrawText(keyLabel, rect.x+4, rect.y+4, 24, WHITE);
    }
}

void initKeyboard() {
    const int topRowCount = 3;
    const int bottomRowCount = 2;
    const int rowCount = topRowCount + bottomRowCount;
    const float keyboardHeight = rowCount * KEY_SIZE + 
        (rowCount - 2) * KEY_GAP + KEY_GROUP_GAP;
    const float halfHeight = UI_SCALE_H / 2.0f;

    float rowY = halfHeight + VIEWFINDER_HEIGHT + 
        (halfHeight - VIEWFINDER_HEIGHT - keyboardHeight) / 2.0f;

    for (int row = 0; row < topRowCount; row++) {
        placeKeyRow(&topKeys[row * 12], topKeyRows[row], rowY);
        rowY += KEY_SIZE + KEY_GAP;
    }

    rowY += KEY_GROUP_GAP - KEY_GAP;

    for (int row = 0; row < bottomRowCount; row++) {
        placeKeyRow(&bottomKeys[row * 14], bottomKeyRows[row], rowY);
        rowY += KEY_SIZE + KEY_GAP;
    }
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
