#pragma once 
#include "raylib.h"

/**
 * Page cursor showing the typing location on page
 */
typedef struct s_cursor {
    Vector2 loc;
    bool typeable;
} Cursor;

void centreCameraOnCursor(Camera2D* camera, Cursor* cursor);
void updateCursor(Cursor* cursor);
void drawCursor(Cursor* cursor);

void handleLineWrapMovements(Cursor* cursor, int vertDistance, int horizDistance);

