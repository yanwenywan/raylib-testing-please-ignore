// constants defines for mingkwai project
#pragma once 
#include "raylib.h"

#define ASSETS "assets/mingkwai/"

// a4 measured in points
#define PAGEWIDTH 595
#define PAGEHEIGHT 842
// default page zoom (world coords) - no autoscaling
#define DEFAULT_WORLD_W 400
#define DEFAULT_WORLD_H 250
// default ui scale (ui coords) - this should autoscale
#define UI_SCALE_W 1600
#define UI_SCALE_H 1000

#define ZOOM_FACTOR 1.05f         // how fast scroll goes

// default font spacings
#define FONT_SIZE 12
#define LETTER_SPACING 2            // gap between glyphs
#define LINE_SPACING 4              // gap between lines (end to start)
#define MARGIN 30

// mingkwai settings
#define TOP_KEYS 36
#define TOP_KEYS_PER_ROW 12
#define BOTTOM_KEYS 29  // 28 keys + none type
#define BOTTOM_KEY_START 4  // bottom row starts at 4
#define BOTTOM_KEYS_PER_ROW 14
#define OPTIONS_COUNT 8  
#define MAX_DICTIONARY_FIELDS 5  // k1, k2, slot number (1-8), skew (for display), character

// file settings
#define MINGKWAI_EXTENSION "mingkwai"
#define DEFAULT_EXPORT_EXTENSION "png"
// pt is always 72=1in, so real px per pt is 300/72
#define POINTS_PER_IN 72
#define IMAGE_DPI 300

// static consts
static const Rectangle pageBox = { 0, 0, PAGEWIDTH, PAGEHEIGHT };
