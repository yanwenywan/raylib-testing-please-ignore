#pragma once
#include "global.h"
#include "mingkwai/dictionary.h"
#include "raylib.h"
#include "cursor.h"
#include "page.h"

extern Screen mingkwaiScreen; 

void ming_init();
void ming_update(float dt);
void ming_draw();
void ming_unload();

typedef struct {
    Cursor cursor;
    Camera2D camera;
    Vector2 lastMousePosScreen;
    
    Font typeFont;
    
    Page openPage;
    const Entry* focusedEntry;
    char keyBuffer[2];  // buffer of typed characters: top and bottom
    char focusedKey;  // 0 or 1 for top or bottom
    
    bool isDialogShowing;  // whether a dialog box is showing (and hence, to
                           // skip all updates to the screen)
    bool lockedOnCursor;  // whether or not the camera should follow the cursor
    bool focusInverted;  // if the focus should be inverted from the focused key
    bool isPanning;  // if the page is currently being dragged
} MingkwaiState;

typedef enum {
    KTOP = 0,
    KBOTTOM
} MingkwaiKeySection;

/**
 * Call when a key from the top or bottom row is pressed, will place it into
 * the active buffer.
 * If the TOP is pressed and focus is at the top, moves focus to the bottom.
 * If focus is at the bottom, do nothing.
 */
void ming_keyPressed(char key, MingkwaiKeySection section);

/**
 * Call when the selector keys 1-8 are pressed. Expects ONE-INDEXED number, so
 * 1-8 
 */
void ming_selectorPressed(int index);

/**
 * Clears the buffer without typing anything
 */
void ming_clearBuffer();
