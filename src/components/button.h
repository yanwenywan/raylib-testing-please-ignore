#pragma once
#include "raylib.h"

typedef enum {
    B_NONE = 0, B_HOVER, B_PRESSED
} ButtonState;

/**
 * All the information needed to draw a text using raylib defaults
 */
typedef struct SimpleText {
    int posX;
    int posY;
    int fontSize;
    Color color;
    char* text;
} SimpleText;

SimpleText makeSimpleText(char* text, int posX, int posY, int fontSize, 
                          Color color);
/** Quick way to call a drawtext command */
void SimpleText_draw(SimpleText* this); 

/**
 * Simple press button drawn using primitives
 * Assumes world space
 */
typedef struct SimpleButton {
    Rectangle rect;
    Color offColor;
    Color pressedColor;
    SimpleText label;
    // action run when pressed - &NOOP is a convenient no-op
    void (*action)();
    // changes to true when activated (useful if you handle actions differently)
    bool active;
    ButtonState state;
} SimpleButton;

/** A function that does nothing */
void NOOP();

SimpleButton makeSimpleButton(Rectangle rect, void (*action)(), Color offColor, 
                              Color pressedColor, SimpleText label);
/** Requires a camera2d env */
void Button_update(SimpleButton* this, Camera2D camera);
/** Assumes a camera2d env */
void Button_draw(SimpleButton* this);
