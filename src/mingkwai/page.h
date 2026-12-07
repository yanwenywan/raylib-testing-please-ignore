#pragma once 
#include "raylib.h"

/**
 * Mingkwai has several components which are characters kerned/distorted to fit
 * into one part of a character, with this you can type up to 90,000 characters.
 * Skew describes how the glyph should be distorted when rendered
 */
typedef enum e_skew {
    SKEW_NONE = 'N',
    SKEW_LEFT = 'L',
    SKEW_LEFTISH = 'l',  // for e.g. 亻 which are already left but not enough
    SKEW_RIGHT = 'R',
    SKEW_TOP = 'T',
    SKEW_BOTTOM = 'B'
} Skew;

/**
 * One "glyph" printed on a page. this can be a whole character, or a character
 * part
 */
typedef struct s_glyph {
    /** Position in points */
    Vector2 pos;
    Skew skew;
    const char* glyph;
    /** Whether the glyph is owned by this object (read from a file) or 
     * referenced from the entries list */
    bool ownedChar;
} Glyph;


/**
 * One A4 page of mingkwai text
 */
typedef struct s_page {
    Glyph* glyphList;  // stb arraylist
    char* savePath;
} Page;

/** Frees memory used in page */
void freePage(Page page);

