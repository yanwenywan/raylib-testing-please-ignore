#include "filemanager.h"
#include "constants.h"
#include "mingkwai/font.h"
#include "mingkwai/page.h"
#include "nfd.h"
#include "raylib.h"
#include "tsv.h"
#include "stb_ds.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define GLYPH_FIELDS 4
#define FLOAT_PRECISION 9
#define BUFFER_SIZE 512

static bool writeMingkwaiFile(FILE* stream, const Page* page);
static bool readMingkwaiFile(FILE* stream, Page* page, const char* path);


nfdresult_t pageSaveAs(Page *page) {
    nfdchar_t* outPath = nullptr;
    nfdresult_t result = NFD_SaveDialog(MINGKWAI_EXTENSION, nullptr, &outPath);
    switch (result) {
        case NFD_CANCEL:
            TraceLog(LOG_INFO, "User cancelled save action");
            return NFD_CANCEL;
        case NFD_ERROR:
            TraceLog(LOG_ERROR, "Save dialog failed with error: %s", 
                NFD_GetError());
            return NFD_ERROR;
        case NFD_OKAY: 
    }

    if (page->savePath != nullptr) {
        TraceLog(LOG_INFO, "Overwriting existing page save location %s",
            page->savePath);
        free(page->savePath);
    }
    // add .mingkwai extension if necessary
    if (!IsFileExtension(outPath, "." MINGKWAI_EXTENSION)) {
        const char extension[] = "." MINGKWAI_EXTENSION;
        size_t len = strlen(outPath);
        char* extended = realloc(outPath, len + sizeof(extension));
        if (extended == nullptr) {
            TraceLog(LOG_ERROR, "Failed to save page to %s, failed at "
                "realloc when adding extension .mingkwai", outPath);
            free(outPath);
            return NFD_ERROR;
        }
        memcpy(extended + len, extension, sizeof(extension));
        outPath = extended;
    }
    TraceLog(LOG_INFO, "Saving page to %s", outPath);
    page->savePath = outPath;

    bool success = pageSave(page);
    if (!success) {
        TraceLog(LOG_ERROR, "Failed to save page at location %s!", page->savePath);
        return NFD_ERROR;
    }
    
    return NFD_OKAY;
}

Page pageLoadDialog(nfdresult_t* outResult) {
    Page page = {};
    
    nfdchar_t* loadPath = nullptr;
    nfdresult_t result = NFD_OpenDialog(MINGKWAI_EXTENSION, nullptr, &loadPath);
    switch (result) {
        case NFD_ERROR:
            TraceLog(LOG_ERROR, "Load dialog failed with error: %s", 
                NFD_GetError());
            *outResult = NFD_ERROR;
            return page;
        case NFD_CANCEL:
            TraceLog(LOG_INFO, "User cancelled load page");
            *outResult = NFD_CANCEL;
            return page;
        case NFD_OKAY:
    }

    if (!IsFileExtension(loadPath, "." MINGKWAI_EXTENSION)) {
        TraceLog(LOG_ERROR, "Trying to open non mingkwai file %s", loadPath);
        return page;
    }

    bool success;
    page = pageLoad(loadPath, &success);
    *outResult = success ? NFD_OKAY : NFD_ERROR;
    return page;
}

nfdresult_t pageExportDialog(const Page *page) {
    nfdchar_t* outPath = nullptr;
    nfdresult_t result = NFD_SaveDialog(DEFAULT_EXPORT_EXTENSION, nullptr, &outPath);
    switch (result) {
        case NFD_CANCEL:
            TraceLog(LOG_INFO, "User cancelled export action");
            return NFD_CANCEL;
        case NFD_ERROR:
            TraceLog(LOG_ERROR, "Export dialog failed with error: %s", 
                NFD_GetError());
            return NFD_ERROR;
        case NFD_OKAY: 
    }

    // add .png extension if necessary
    if (!IsFileExtension(outPath, "." DEFAULT_EXPORT_EXTENSION)) {
        const char extension[] = "." DEFAULT_EXPORT_EXTENSION;
        size_t len = strlen(outPath);
        char* extended = realloc(outPath, len + sizeof(extension));
        if (extended == nullptr) {
            TraceLog(LOG_ERROR, "Failed to export page to %s, failed at "
                "realloc when adding extension .png", outPath);
            free(outPath);
            return NFD_ERROR;
        }
        memcpy(extended + len, extension, sizeof(extension));
        outPath = extended;
    }
    TraceLog(LOG_INFO, "Saving page to %s", outPath);

    bool success = pageExport(page, outPath);
    free(outPath);
    if (!success) {
        TraceLog(LOG_ERROR, "Failed to save page at location %s!", page->savePath);
        return NFD_ERROR;
    }
    
    return NFD_OKAY;

}

bool pageSave(const Page *page) {
    FILE* file = fopen(page->savePath, "w");
    if (file == nullptr) {
        TraceLog(LOG_ERROR, "Failed to open file as write at %s", page->savePath);
        return false;
    }

    bool success = writeMingkwaiFile(file, page);
    if (!success) {
        fclose(file);
        return false;
    }

    fclose(file);
    TraceLog(LOG_INFO, "Saved page to %s", page->savePath);
    return true;
}

Page pageLoad(char *path, bool *result) {
    Page page = {0};
    
    FILE* file = fopen(path, "r");
    if (file == nullptr) {
        TraceLog(LOG_ERROR, "Failed to open file as read at %s", path);
        *result = false;
        fclose(file);
        return page;
    }

    bool success = readMingkwaiFile(file, &page, path);
    fclose(file);
    *result = success;

    if (success) {
        page.savePath = path;
        return page;
    } else {
        return (Page){0};
    }
}

bool pageExport(const Page *page, const char *path) {
    const float pixelPerPt = (float) IMAGE_DPI / POINTS_PER_IN;
    const int width = (int)( PAGEWIDTH * pixelPerPt );
    const int height = (int)( PAGEHEIGHT * pixelPerPt );
    RenderTexture2D texture = LoadRenderTexture(width, height);
    Camera2D camera = {
        (Vector2){0, 0}, (Vector2){0, 0},
        0, pixelPerPt
    };
    
    BeginTextureMode(texture);
    ClearBackground(RAYWHITE);
    BeginMode2D(camera);
    for (int i = 0; i < arrlen(page->glyphList); i++) {
        drawTypewriterGlyph(page->glyphList[i], FONT_SIZE, 0, BLACK);
    }
    EndMode2D();
    EndTextureMode();

    Image outImage = LoadImageFromTexture(texture.texture);
    // comes out as upside down otherwise since raylib coords are top down but 
    // opengl are bottom up
    ImageFlipVertical(&outImage);  
    
    bool result = ExportImage(outImage, path);
    if (!result) {
        TraceLog(LOG_ERROR, "Failed to export image (%d x %d Image) to %s",
            outImage.width, outImage.height, path);
    }

    UnloadRenderTexture(texture);
    UnloadImage(outImage);
    
    return result;
}

// =========================================================================

/**
 * Writes a mingkwai file as a tsv of glyphs, specifically of the form
 * posx    posy    skew    glyph
 */
static bool writeMingkwaiFile(FILE* stream, const Page* page) {
    // write float as string with 9 digits, char space is set at 32 because
    // idk how big it does
    char posX[32] = {};
    char posY[32] = {};
    // skew is a char enum - extra space is for null termination
    char skew[2] = {};
    // assemble field pointers - glyph will be set directly
    const char* fields[GLYPH_FIELDS] = {posX, posY, skew, nullptr};

    for (int i = 0; i < arrlen(page->glyphList); i++) {
        Glyph glyph = page->glyphList[i];
        snprintf(posX, sizeof(posX), "%.*f", FLOAT_PRECISION, glyph.pos.x);
        snprintf(posY, sizeof(posY), "%.*f", FLOAT_PRECISION, glyph.pos.y);
        skew[0] = glyph.skew;
        fields[GLYPH_FIELDS - 1] = glyph.glyph;

        bool result = writeTsvLine(fields, GLYPH_FIELDS, stream);
        if (!result) return result;
    }

    return true;
}

/**
 * Reads a mingkwai file from a tsv of glyphs. Returns false on any failure.
 * Note: assumes the page is zeroed
 */
static bool readMingkwaiFile(FILE* stream, Page* page, const char* path) {
    TraceLog(LOG_INFO, "Loading file at %s", path);

    arrclear(page->glyphList);

    char buffer[BUFFER_SIZE] = {};
    char* fields[GLYPH_FIELDS] = {};

    while (!feof(stream)) {
        if (!readFileLine(buffer, BUFFER_SIZE, stream)) {
            if (ferror(stream)) {
                TraceLog(LOG_ERROR, "ferror: failed when reading mingkwai file");
                return false;
            }
            continue;
        }

        splitBufferOnTabs(fields, GLYPH_FIELDS, buffer);

        char* strtofEnd; 
        float x = strtof(fields[0], &strtofEnd);
        if (strtofEnd == fields[0] || *strtofEnd != 0 || !isfinite(x)) {
            TraceLog(LOG_ERROR, "Failed to parse glyph x: %s", fields[0]);
            return false;
        }
        
        float y = strtof(fields[1], &strtofEnd);
        if (strtofEnd == fields[1] || *strtofEnd != 0 || !isfinite(y)) {
            TraceLog(LOG_ERROR, "Failed to parse glyph y: %s", fields[1]);
            return false;
        }

        Skew skew = fields[2][0];  // since skew is a char enum
        switch (skew) {
            case SKEW_LEFT:
            case SKEW_LEFTISH:
            case SKEW_RIGHT:
            case SKEW_TOP:
            case SKEW_BOTTOM:
            case SKEW_NONE:
                break;
            default:
                TraceLog(LOG_ERROR, "Failed to parse skew: %s", fields[2]);
                return false;
        }

        char* letter = strdup(fields[3]);
        
        Glyph glyph = { (Vector2){x, y}, skew, letter, true };
        arrpush(page->glyphList, glyph);
    }

    TraceLog(LOG_INFO, "Finished loading file");
    return true;
}
