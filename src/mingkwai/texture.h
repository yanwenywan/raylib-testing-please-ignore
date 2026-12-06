#pragma once 

#include "raylib.h"

typedef struct {
    Texture2D atlas;
    int texWidth;
    int texHeight;
} TextureAtlas;

typedef struct {
    const TextureAtlas* atlas;
    /** index of the texture on the atlas, treating it as a flat 0-indexed arr */
    int idx;
} AtlasTexture;

/**
 * texWidth, texHeight: height and width of an individual texture on an atlas
 * image. Expects this to divide exactly, will discard any partial extras.
 * 
 * remember to unload the texture atlas when you're done
 */
TextureAtlas loadTextureAtlas(const char* path, int texWidth, int texHeight);

/**
 * Draws the texture part using DrawTextureRec
 */
void drawAtlasTexture(AtlasTexture texture, Rectangle destRect, 
                      Vector2 origin, float rotation, Color tint);

void unloadTextureAtlas(TextureAtlas atlas);


