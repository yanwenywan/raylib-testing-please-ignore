#include "filemanager.h"
#include "constants.h"
#include "mingkwai/page.h"
#include "nfd.h"
#include "raylib.h"
#include "tsv.h"
#include "stb_ds.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define GLYPH_FIELDS 4
#define FLOAT_PRECISION 9

static bool writeMingkwaiFile(FILE* file, const Page* page);
static bool readMingkwaiFile(FILE* file, Page* page);


nfdresult_t pageSaveAs(Page *page) {
    nfdchar_t* outPath = nullptr;
    nfdresult_t result = NFD_SaveDialog(MINGKWAI_EXTENSION, nullptr, &outPath);
    switch (result) {
        case NFD_OKAY:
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
            break;
        case NFD_CANCEL:
            TraceLog(LOG_INFO, "User cancelled save action");
            return NFD_CANCEL;
        case NFD_ERROR:
            TraceLog(LOG_ERROR, "Save dialog failed with error: %s", 
                NFD_GetError());
            return NFD_ERROR;
    }

    bool success = pageSave(page);
    if (!success) {
        TraceLog(LOG_ERROR, "Failed to save page at location %s!", page->savePath);
        return NFD_ERROR;
    }
    
    return NFD_OKAY;
}

nfdresult_t pageLoadDialog(Page *page) {
    return NFD_ERROR;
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
    return true;
}

Page pageLoad(const char *path, bool *result) {
    Page page = {0};
    
    FILE* file = fopen(path, "r");
    if (file == nullptr) {
        TraceLog(LOG_ERROR, "Failed to open file as read at %s", path);
        *result = false;
        fclose(file);
        return page;
    }

    bool success = readMingkwaiFile(file, &page);
    fclose(file);
    *result = success;

    return success ? page : (Page){0};
}

bool pageExport(const Page *page, const char *path) {
    // TODO
    return false;
}

// =========================================================================

/**
 * Writes a mingkwai file as a tsv of glyphs, specifically of the form
 * posx    posy    skew    glyph
 */
static bool writeMingkwaiFile(FILE* file, const Page* page) {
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

        bool result = writeTsvLine(fields, GLYPH_FIELDS, file);
        if (!result) return result;
    }

    return true;
}

/**
 * Reads a mingkwai file from a tsv of glyphs
 */
static bool readMingkwaiFile(FILE* file, Page* page) {
    // TODO
    TraceLog(LOG_INFO, "TODO: not reading.");
    return false;
}