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

/* ====================================
 * Mapping functions for char -> key idx
 * ==================================== */

int topCharToIndex(char top) {
    switch (top) {
        case 'Q': return 0;
        case 'q': return 1;
        case 'w': return 2;
        case 'e': return 3;
        case 'r': return 4;
        case 't': return 5;
        case 'y': return 6;
        case 'u': return 7;
        case 'i': return 8;
        case 'o': return 9;
        case 'p': return 10;
        case 'P': return 11;
        case 'A': return 12;
        case 'a': return 13;
        case 's': return 14;
        case 'd': return 15;
        case 'f': return 16;
        case 'g': return 17;
        case 'h': return 18;
        case 'j': return 19;
        case 'k': return 20;
        case 'l': return 21;
        case 'L': return 22;
        case 'K': return 23;
        case 'X': return 24;
        case 'Z': return 25;
        case 'z': return 26;
        case 'x': return 27;
        case 'c': return 28;
        case 'v': return 29;
        case 'b': return 30;
        case 'n': return 31;
        case 'm': return 32;
        case 'M': return 33;
        case 'N': return 34;
        case 'B': return 35;
        default: return -1;
    }
}

int bottomCharToIndex(char bottom) {
    switch (bottom) {
        case 'W': return 0;
        case 'Q': return 1;
        case 'q': return 2;
        case 'w': return 3;
        case 'e': return 4;
        case 'r': return 5;
        case 't': return 6;
        case 'y': return 7;
        case 'u': return 8;
        case 'i': return 9;
        case 'o': return 10;
        case 'p': return 11;
        case 'P': return 12;
        case 'O': return 13;
        case 'S': return 14;
        case 'A': return 15;
        case 'a': return 16;
        case 's': return 17;
        case 'd': return 18;
        case 'f': return 19;
        case 'g': return 20;
        case 'h': return 21;
        case 'j': return 22;
        case 'k': return 23;
        case 'l': return 24;
        case 'L': return 25;
        case 'K': return 26;
        case 'J': return 27;
        default: return -1;
    }
}
