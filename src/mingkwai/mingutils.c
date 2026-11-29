#include "mingutils.h"
#include "constants.h"
#include "raylib.h"
#include <math.h>

inline Vector2 pageStartLoc() {
    return (Vector2){
        (float)PAGEWIDTH - MARGIN - FONT_SIZE,
        (float)MARGIN
    };
}

inline Vector2 pageEndLoc() {
    float pageEndPos = MARGIN + floorf(
        (float)(PAGEHEIGHT - 2*MARGIN - FONT_SIZE) / (FONT_SIZE + LETTER_SPACING)
    ) * (FONT_SIZE + LETTER_SPACING);  // basically the last y pos on-grid and in-margin
    float pageLeftPos = PAGEWIDTH - MARGIN - floorf(
        (float)(PAGEWIDTH - 2*MARGIN) / (FONT_SIZE + LINE_SPACING)
    ) * (FONT_SIZE + LINE_SPACING);  // last x pos on-grid and in-margin

    return (Vector2){pageLeftPos, pageEndPos};
}