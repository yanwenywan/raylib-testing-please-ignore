#include "font.h"

#include "mingkwai/page.h"
#include "raylib.h"
#include "rlgl.h"
#include "stb_ds.h"
#include "stb_truetype.h"

// idea is to load font into 4096 char chunks

#define FONT_PX 48  // base px size of font
#define CODEPOINTS_PER_CHUNK 4096
#define FIRST_POINT 0x20  // these were values found from the font file by claude
#define LAST_POINT 0x10ffff
#define FALLBACK_CODEPOINT 0xfffd  // the � symbol

typedef struct {
    Font font;
    int firstCodepoint;
    int lastCodepoint;
} FontChunk;

void drawTextWithSkew(Glyph glyph, int fontSize, Vector2 scale, Vector2 offset,
    int spacing, Color tint);
int* findFontCodepoints(const unsigned char* fileData);
bool loadChunk(const unsigned char* fileData, int dataSize, 
    int* codepoints, int count);
void freeGlyphImages(Font* font);
const Font* fontForCodepoint(int codepoint);
float advanceGlyph(const Font* font, int codepoint, float fontSize);


static FontChunk* fontChunks = nullptr;  // stb arraylist
static RenderTexture tempSkewTexture;


bool loadTypewriterFont(const char *path) {
    int dataSize = 0;
    unsigned char* data = LoadFileData(path, &dataSize);

    if (data == nullptr) {
        TraceLog(LOG_ERROR, "Failed to load typewriter font from %s", path);
        return false;
    }

    int* allCodepoints = findFontCodepoints(data);
    if (allCodepoints == nullptr) {
        TraceLog(LOG_ERROR, "Failed to load font codepoints from %s", path);
        UnloadFileData(data);
        return false;
    }

    int codepointCount = arrlen(allCodepoints);
    bool allLoaded = true;

    for (int blockStart = 0; 
            blockStart < codepointCount && allLoaded; 
            blockStart += CODEPOINTS_PER_CHUNK) {
        int remaining = codepointCount - blockStart;
        int count = remaining < CODEPOINTS_PER_CHUNK 
            ? remaining : CODEPOINTS_PER_CHUNK;
        allLoaded = loadChunk(data, dataSize, &allCodepoints[blockStart], count);
    }

    arrfree(allCodepoints);
    UnloadFileData(data);
    
    tempSkewTexture = LoadRenderTextureEx(FONT_PX, FONT_PX, BLEND_ALPHA);

    // if failed to load
    if (!allLoaded) unloadTypewriterFont();

    TraceLog(LOG_INFO, "Typewriter font: %d codepoints in %d chunks.", 
        codepointCount, arrlen(fontChunks));
    return allLoaded;
}

void unloadTypewriterFont() {
    for (int chunk = 0; chunk < arrlen(fontChunks); chunk++) {
        UnloadFont(fontChunks[chunk].font);
    }
    arrfree(fontChunks);
    UnloadRenderTexture(tempSkewTexture);
}

/**
 * Draws UTF-8 string by taking from the correct font file for each glyph
 */
void drawTypewriterText(const char *text, Vector2 position, float fontSize, 
                        float spacing, Color tint) {
    // position is the starting position, pos is what we use to track the pos
    // of the current glyph
    Vector2 pos = position;

    while (*text != '\0') {
        int byteCount = 0;
        int codepoint = GetCodepointNext(text, &byteCount);
        text += byteCount;

        if (codepoint == '\n') {
            pos.x = position.x;
            pos.y += fontSize;
            continue;
        }

        const Font* font = fontForCodepoint(codepoint);
        if (font == nullptr) {
            codepoint = FALLBACK_CODEPOINT;
            font = fontForCodepoint(codepoint);
        }
        if (font == nullptr) continue;  // give up!

        if (codepoint != ' ' && codepoint != '\t') {
            DrawTextCodepoint(*font, codepoint, pos, fontSize, tint);
        }

        pos.x += advanceGlyph(font, codepoint, fontSize) + spacing;
    }
}

/**
 * Draws a mingkwai glyph object
 */
void drawTypewriterGlyph(Glyph glyph, float fontSize, float spacing, Color tint) {
    Vector2 skewScale = {0};
    Vector2 skewOffset = {0};
    switch (glyph.skew) {
        case SKEW_NONE:
            drawTypewriterText(glyph.glyph, glyph.pos, fontSize, spacing, tint);
            return;
        case SKEW_LEFT:
            skewScale = (Vector2){0.5, 1};
            break;
        case SKEW_LEFTISH:
            skewScale = (Vector2){0.7, 1};
            break;
        case SKEW_RIGHT:
            skewScale = (Vector2){0.6, 1};
            // the offset needs to account for the scale
            skewOffset = (Vector2){(0.4/0.6)*fontSize, 0};
            break;
        case SKEW_TOP:
            skewScale = (Vector2){1, 0.5};
            break;
        case SKEW_BOTTOM:
            skewScale = (Vector2){1, 0.5};
            skewOffset = (Vector2){0, (0.5/0.5)*fontSize};
            break;
    }

    drawTextWithSkew(glyph, fontSize, skewScale, skewOffset, spacing, tint);
}

/**
 * Draws a single codepoint, if we can find it in the font
 */
void drawCodepoint(int codepoint, Vector2 position, float fontSize, Color tint) {
    const Font* font = fontForCodepoint(codepoint);
    if (font != nullptr) {
        DrawTextCodepoint(*font, codepoint, position, fontSize, tint);
    }
}

// ===================================================

/**
 * Draws a glyph with a custom x scale and y scale
 * This lets us draw skewed characters using a custom transformation matrix
 * 
 * scale: the scale of the character to use, e.g. RIGHT: (0.6, 1)
 * offset: where the character is drawn - e.g. RIGHT: (0.4*fontSize, 0)
 */
void drawTextWithSkew(Glyph glyph, int fontSize, Vector2 scale, Vector2 offset,
                      int spacing, Color tint) {
    rlPushMatrix();
    rlTranslatef(glyph.pos.x, glyph.pos.y, 0.0f);
    rlScalef(scale.x, scale.y, 1.0f);
    drawTypewriterText(glyph.glyph, offset, fontSize, spacing, tint);
    rlPopMatrix();
}

/** 
 * Returns every codepoint the font maps to a glyph, in ascending order, in
 * an stb arraylist. Returns null on failure.
 * 
 * Array requires freeing btw
 */
int* findFontCodepoints(const unsigned char* fileData) {
    stbtt_fontinfo fontInfo;
    if (!stbtt_InitFont(&fontInfo, fileData, stbtt_GetFontOffsetForIndex(fileData, 0))) {
        return nullptr;
    }

    int* codepoints = nullptr;
    for (int pt = FIRST_POINT; pt <= LAST_POINT; pt++) {
        if (stbtt_FindGlyphIndex(&fontInfo, pt) != 0)  {
            arrput(codepoints, pt);
        }
    }
    return codepoints;
}

/**
 * Loads a single set of codepoints into one texture (Font) and appends to 
 * FontChunks
 */
bool loadChunk(const unsigned char* fileData, int dataSize, 
               int* codepoints, int count) {
    Font font = LoadFontFromMemory(".ttf", fileData, dataSize, FONT_PX, 
        codepoints, count);
    
    if (font.texture.id == 0) {
        TraceLog(LOG_ERROR, "Typewriter font failed to load chunk "
            "starting at U+%04X", codepoints[0]);
        return false;
    }

    SetTextureFilter(font.texture, TEXTURE_FILTER_BILINEAR);
    freeGlyphImages(&font);

    FontChunk chunk = { font, codepoints[0], codepoints[count-1] };
    arrput(fontChunks, chunk);
    return true;
}

/** 
 * Free the generated single-glyph images as we use the combined texture atlas
 * to draw. 
 */
void freeGlyphImages(Font* font) {
    for (int glyph = 0; glyph < font->glyphCount; glyph++) {
        UnloadImage(font->glyphs[glyph].image);
        font->glyphs[glyph].image = (Image){0};
    }
}

/** 
 * Binary search over fontChunks to find the right file to use. returns
 * nullptr if not found
 */
const Font* fontForCodepoint(int codepoint) {
    int low = 0;
    int high = arrlen(fontChunks) - 1;

    while (low <= high) {
        int middle = low + (high - low) / 2;
        const FontChunk* chunk = &fontChunks[middle];

        if (codepoint < chunk->firstCodepoint) {
            high = middle - 1;
        }
        else if (codepoint > chunk->lastCodepoint) {
            low = middle + 1;
        }
        else {
            return &chunk->font;
        }
    }

    TraceLog(LOG_WARNING, "Failed to find font chunk for codepoint U+%04X", codepoint);
    return nullptr;
}

/**
 * Horizontal advance for a glyph so next glyph is drawn correctly
 */
float advanceGlyph(const Font* font, int codepoint, float fontSize) {
    int glyphIndex = GetGlyphIndex(*font, codepoint);
    float scale = fontSize / (float)font->baseSize;
    int xAdvance = font->glyphs[glyphIndex].advanceX;
    float advance = xAdvance != 0 ? (float) xAdvance : font->recs[glyphIndex].width;
    return advance * scale;
}
