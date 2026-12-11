#include "popups.h"
#include "raylib.h"

// bit of strange logic to account for certain operations which are blocking
// e.g. file dialogs when mingkwai is saved block the thread, so everything is
// paused for the n or so seconds that it is open and the user is plonking about.
// To make sure the popup still pops up correctly, we ignore a single last dt
// over the threshold / cap it at the threshold
// Since multiple popups update a frame, if a dt comes that is identical to the
// last dt, we assume it's from the same frame
#define THRESHOLD 0.05f
static float lastDt = 0;

Popup Popup_new(Rectangle rect, const char *text, int fontSize,
                Color fillColor, Color borderColor, Color textColor, 
                float expiryTime, float fadeTime) {
    Popup new = {
        .rect = rect,
        .text = text,
        .fillColor = fillColor,
        .borderColor = borderColor,
        .textColor = textColor,
        .fontSize = fontSize,
        .expiryTime = expiryTime,
        .fadeTime = fadeTime,
        ._timeShowing = 0
    };
    return new;
}

void Popup_popup(Popup *this) {
    this->_timeShowing = this->expiryTime;
}

void Popup_update(Popup *this, float dt) {
    if (dt > THRESHOLD && (lastDt <= THRESHOLD || dt == lastDt)) {
        // if this dt is very large, the last one wasn't, or the last one is
        // identical to this one (same frame)
        // clamp to threshold
        dt = THRESHOLD;
    }
    
    this->_timeShowing -= dt;
    if (this->_timeShowing < 0) {
        this->_timeShowing = 0;
    }
    
    lastDt = dt;
}

void Popup_draw(Popup *this) {
    if (this->_timeShowing <= 0) {
        return;
    }
    
    Color realFill = this->fillColor;
    Color realBorder = this->borderColor;
    Color realText = this->textColor;

    if (this->fadeTime >= 0 && this->_timeShowing < this->fadeTime) {
        float fadeFactor = (this->_timeShowing / this->fadeTime);
        realFill.a *= fadeFactor;
        realBorder.a *= fadeFactor;
        realText.a *= fadeFactor;
    }

    DrawRectangleRec(this->rect, realFill);
    DrawRectangleLinesEx(this->rect, 2, realBorder);
    Vector2 textPos = { 
        this->rect.x + TEXTBOX_PADDING, 
        this->rect.y + TEXTBOX_PADDING 
    };
    DrawTextEx(GetFontDefault(), this->text, textPos, 
        this->fontSize, 1, realText);
}
