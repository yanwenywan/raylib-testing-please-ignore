#pragma once
#include "global.h"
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
    bool lockedOnCursor;
    Camera2D camera;
    Page openPage;
    /** Buffer of typed characters: top, bottom */
    char keyBuffer[2];
} MingkwaiState;

typedef struct {
    Camera2D camera;
} MingkwaiUi;
