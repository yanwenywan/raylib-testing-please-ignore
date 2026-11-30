#pragma once 
#include "mingkwai/mingkwai.h"

void mingUi_init();
void mingUi_update(MingkwaiState* state);
/** assumes this is within BeginDrawing() */
void mingUi_draw(MingkwaiState* state);
void mingUi_unload();
