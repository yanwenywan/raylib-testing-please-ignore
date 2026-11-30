// loads the typewriter font in chunks because around 32k chars is too large for
// the gpu to load at once in 48px
#pragma once
#include "page.h"
#include "raylib.h"

/** Loads the typewriter font (kinghwa old song), returns true on success */
bool loadTypewriterFont(const char* path);

void unloadTypewriterFont();

void drawTypewriterText(const char* text, Vector2 position, float fontSize,
    float spacing, Color tint);

void drawTypewriterGlyph(Glyph glyph, float fontSize, float spacing, Color tint);

void drawCodepoint(int codepoint, Vector2 position, float fontSize, Color tint);




