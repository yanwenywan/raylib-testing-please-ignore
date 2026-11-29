#pragma once
#include "raylib.h"

/** First possible (x,y) cursor position that is on-grid and within margin */
Vector2 pageStartLoc();

/** Last possible (x,y) cursor position that is on-grid and within margin */
Vector2 pageEndLoc();