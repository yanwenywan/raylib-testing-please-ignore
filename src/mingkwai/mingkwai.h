#pragma once
#include "global.h"
#include "mingkwai/loader.h"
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
    const Entry* focusedEntry;
    /** Buffer of typed characters: top, bottom */
    char keyBuffer[2];

    Font typeFont;
} MingkwaiState;

