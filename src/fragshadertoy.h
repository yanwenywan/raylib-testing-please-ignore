#pragma once
#include "global.h"

extern Screen shaderScreen;

void FragShaderToy_init();

/** dt: frame time */
void FragShaderToy_update(float dt);

void FragShaderToy_draw();

void FragShaderToy_unload();
