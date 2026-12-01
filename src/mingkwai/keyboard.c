#include "keyboard.h"
#include "mingkwai/mingkwai.h"
#include "mingkwai/mingutils.h"
#include "raylib.h"
#include <stdio.h>

char getLetterPressed();
int getNumberPressed();

void handleKeyInput(MingkwaiState *state) {
    if (IsKeyPressed(KEY_ESCAPE)) {
        ming_clearBuffer();
    }
    
    char c = getLetterPressed();

    state->focusInverted = IsKeyDown(KEY_LEFT_ALT) || IsKeyDown(KEY_RIGHT_ALT);
    bool isTopFocused = state->focusedKey == 0 != state->focusInverted;  // !=: xor

    if (isTopFocused) {
        if (topCharToIndex(c) != -1) {
            ming_keyPressed(c, KTOP);
        }
    } else {
        if (bottomCharToIndex(c) != -1)  {
            ming_keyPressed(c, KBOTTOM);
        }
    }

    int n = getNumberPressed();
    if (n != 0) {
        ming_selectorPressed(n);
    }
}

/**
 * Manually gets the letter pressed on the keyboard, returns zero if none is
 */
char getLetterPressed() {
    bool shift = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
    for (int key = KEY_A; key <= KEY_Z; key++) {
        if (IsKeyPressed(key)) {
            return shift ? (char)key : (char)(key + 32);
        }
    }
    return 0;
}

/** Gets the number key pressed between 1 and 8, or zero if none */
int getNumberPressed() {
    for (int key = KEY_ONE; key <= KEY_EIGHT; key++) {
        if (IsKeyPressed(key)) {
            return key - KEY_ONE + 1;
        }
    }
    return 0;
}
