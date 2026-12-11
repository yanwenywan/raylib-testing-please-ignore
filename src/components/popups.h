// components for popup windows etc
#pragma once
#include "raylib.h"
#include "button.h"

#define TEXTBOX_PADDING 5

/**
 * A pop-up message that appears and disappears after a specific time, contains
 * simple text. 
 */
typedef struct {
    Rectangle rect;
    Color fillColor;
    Color borderColor;
    Color textColor;
    int fontSize;
    float expiryTime;
    // automatic fading of the popup - should be leq expiry time. The popup will
    // be fully opaque for the duration of (expiryTime - fadeTime) then fade so
    // that it disappears when expiryTime is up
    // set to 0 to disable fade
    float fadeTime; 
    // this class will not free the text
    const char* text;

    // private
    float _timeShowing;
} Popup;

Popup Popup_new(Rectangle rect, const char* text, int fontSize,
                Color fillColor, Color borderColor, Color textColor, 
                float expiryTime, float fadeTime);
/** Shows a popup */
void Popup_popup(Popup* this);
void Popup_update(Popup* this, float dt);
/** Expects to be drawn in an appropriate UI camera env */
void Popup_draw(Popup* this);


/**
 * TODO: INCOMPLETE 
 * 
 * A popup with a yes/no option, and an action to run on yes
 */
typedef struct {
    const Rectangle rect;
    // c23 typeof makes function pointer signatures so much nicer to read
    typeof(void())* yesAction;  
    const Color fillColor;
    const Color borderColor;
    const Color textColor;

    // private
    bool _showing;
    SimpleButton _yesButton;
    SimpleButton _noButton;
} YesNoDialog;

YesNoDialog YesNoDialog_new(Rectangle rect, Color fillColor, Color borderColor,
                            Color textColor, typeof(void())* yesAction);
void YesNoDialog_popup(YesNoDialog* this, Camera2D camera);
/** Expects to be drawn in an appropriate UI camera env */
void YesNoDialog_draw(YesNoDialog* this);
