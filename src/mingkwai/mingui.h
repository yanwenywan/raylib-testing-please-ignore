#pragma once 
#include "mingkwai/mingkwai.h"

typedef enum {
    MINGUI_POPUP_SAVED = 0,
    MINGUI_POPUP_EXPORTED,
    MINGUI_POPUP_SAVE_FAILED,
    MINGUI_POPUP_OPEN_FAILED,
    MINGUI_POPUP_EXPORT_FAILED
} MingUiEvent;

void mingUi_init();
void mingUi_update(MingkwaiState* state, float dt);
/** assumes this is within BeginDrawing() */
void mingUi_draw(MingkwaiState* state);
void mingUi_unload();

void mingUi_notify(MingUiEvent event);
