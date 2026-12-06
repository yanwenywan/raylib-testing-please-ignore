#include "texture.h"
#include "raylib.h"

static Vector2 getStartLocOfTexture(AtlasTexture texture);

TextureAtlas loadTextureAtlas(const char* path, int texWidth, int texHeight) {
    Texture2D texture = LoadTexture(path);
    return (TextureAtlas) {
        texture, texWidth, texHeight
    };
}

void drawAtlasTexture(AtlasTexture texture, Rectangle destRect, 
                      Vector2 origin, float rotation, Color tint) {
    Vector2 srcRectOrigin = getStartLocOfTexture(texture);
    Rectangle srcRect = { 
        srcRectOrigin.x, srcRectOrigin.y, 
        texture.atlas->texWidth, texture.atlas->texHeight
    };

    DrawTexturePro(texture.atlas->atlas, srcRect, destRect, 
        origin, rotation, tint);
}

void unloadTextureAtlas(TextureAtlas atlas) {
    UnloadTexture(atlas.atlas);
}

static Vector2 getStartLocOfTexture(AtlasTexture texture) {
    int numAcross = texture.atlas->atlas.width / texture.atlas->texWidth;
    int numDown = texture.atlas->atlas.height / texture.atlas->texHeight;

    int idxRow = texture.idx / numAcross;
    int idxCol = texture.idx % numAcross;

    if (idxRow < 0 || idxRow >= numAcross || idxCol < 0 || idxCol >= numDown) {
        TraceLog(LOG_FATAL, "Index out of bounds: "
            "On an atlas %d*%d px, with texture size %d*%d (numTextures %d*%d), "
            "tried to retrieve idx %d (worked out as col %d row %d)",
            texture.atlas->atlas.width, texture.atlas->atlas.height,
            texture.atlas->texHeight, texture.atlas->texWidth,
            numAcross, numDown,
            texture.idx, idxCol, idxRow);
    }

    return (Vector2){
        idxCol * texture.atlas->texWidth, 
        idxRow * texture.atlas->texHeight
    };
}
