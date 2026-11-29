// constants defines for mingkwai project
#pragma once 
#include "raylib.h"

#define ASSETS "assets/mingkwai/"

// a4 measured in points
#define PAGEWIDTH 595
#define PAGEHEIGHT 842

// default font spacings
#define FONT_SIZE 12
#define LETTER_SPACING 2            // gap between glyphs
#define LINE_SPACING 4              // gap between lines (end to start)
#define MARGIN 30

// static consts
static const Rectangle pageBox = { 0, 0, PAGEWIDTH, PAGEHEIGHT };
