#pragma once 
#include "raylib.h"

/**
 * Page cursor showing the typing location on page
 */
typedef struct s_cursor {
    Vector2 loc;
    bool typeable;
} Cursor;

/**
 * Because we need to draw the keyboard, this vertically centres the camera s.t.
 * the cursor is at the top 1/4 of the screen
 */
void centreCameraOnCursor(Camera2D* camera, Cursor* cursor);
void updateCursor(Cursor* cursor);
void drawCursor(Cursor* cursor);
/** Moves the cursor automatically down after being typed */
void moveCursor(Cursor* cursor);

void handleLineWrapMovements(Cursor* cursor, int vertDistance, int horizDistance);

