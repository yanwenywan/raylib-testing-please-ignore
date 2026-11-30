#include "cursor.h"
#include "constants.h"
#include "mingutils.h"
#include "util.h"
#include "raylib.h"

void centreCameraOnCursor(Camera2D *camera, Cursor *cursor) {
    camera->target = cursor->loc;
    camera->target.x += (float) FONT_SIZE / 2;
    camera->target.y += (float) FONT_SIZE / 2;

    camera->offset = (Vector2){ GetRenderWidth()/2.0f, GetRenderHeight()*0.25f };
}

void updateCursor(Cursor *cursor) {
    int vertDistance = FONT_SIZE + LETTER_SPACING;
    int horizDistance = FONT_SIZE + LINE_SPACING;
    Vector2 pageEnd = pageEndLoc();
    Vector2 pageStart = pageStartLoc();
    bool shift = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);

    if (IsKeyPressed(KEY_UP) || IsKeyPressedRepeat(KEY_UP)) {
        cursor->loc.y -= vertDistance;
        if (shift) cursor->loc.y = pageStart.y;
    }
    if (IsKeyPressed(KEY_DOWN) || IsKeyPressedRepeat(KEY_DOWN)) {
        cursor->loc.y += vertDistance;
        if (shift) cursor->loc.y = pageEnd.y;
    }
    if (IsKeyPressed(KEY_LEFT) || IsKeyPressedRepeat(KEY_LEFT)) {
        cursor->loc.x -= horizDistance;
        if (shift) cursor->loc.x = pageEnd.x;
    }
    if (IsKeyPressed(KEY_RIGHT) || IsKeyPressedRepeat(KEY_RIGHT)) {
        cursor->loc.x += horizDistance;
        if (shift) cursor->loc.x = pageStart.x;
    }

    handleLineWrapMovements(cursor, vertDistance, horizDistance);

    Rectangle cursorBox = rectFromVecVec(
        cursor->loc, (Vector2){ FONT_SIZE, FONT_SIZE });
    cursor->typeable = checkRectInRect(cursorBox, pageBox);
}

void drawCursor(Cursor *cursor) {
    Color color = cursor->typeable ? RED : LIGHTGRAY;
    DrawRectangleLinesEx(
        rectFromVecVec(cursor->loc, (Vector2){FONT_SIZE, FONT_SIZE}), 
        1.0f, color
    );
}

void moveCursor(Cursor *cursor) {
    // use naive impl for now
    cursor->loc.y += FONT_SIZE + LETTER_SPACING;
}

/** Handles backspace and enter */
void handleLineWrapMovements(Cursor* cursor, int vertDistance, int horizDistance) {
    Vector2 pageStart = pageStartLoc();
    Vector2 pageEnd = pageEndLoc();
    bool atTopOfPage = cursor->loc.y <= pageStart.y;
    bool atRightOfPage = cursor->loc.x >= pageStart.x;
    
    if (IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) {
        if (atTopOfPage && atRightOfPage) return;

        if (atTopOfPage) {
            cursor->loc.y = pageEnd.y;
            cursor->loc.x += horizDistance;
        }
        else {
            cursor->loc.y -= vertDistance;
        }
    }
    else if (IsKeyPressed(KEY_ENTER) || IsKeyPressedRepeat(KEY_ENTER)) {
        // no left margin per se but we cannot enter off the page
        // or to the edge of the page either
        if (cursor->loc.x - horizDistance <= 0) return;

        cursor->loc.y = pageStart.y;
        cursor->loc.x -= horizDistance;
    }
    else if (IsKeyPressed(KEY_HOME)) {
        cursor->loc.y = pageStart.y;
    }
    else if (IsKeyPressed(KEY_END)) {
        cursor->loc.y = pageEnd.y;
    }
}