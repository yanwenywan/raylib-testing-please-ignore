#include "dictionary.h"
#include "constants.h"
#include "page.h"
#include "mingutils.h"
#include "raylib.h"
#include "stb_ds.h"
#include "tsv.h"
#include <errno.h>
#include <limits.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#define BUFFER_SIZE 512

typedef struct {
    int x, y;
} IntPair;

IntPair parseTwoNumberKey(char* field);
int parseSingleNumberKey(char* field);
Skew parseSkew(char* field);
IntPair parseIndexesFromKey(IntPair topKey, IntPair bottomKey);
void addEntryToMap(IntPair idxs, int entrySlot, Skew skew, const char* glyph);

int topCharToIndex(char top);
int bottomCharToIndex(char bottom);


static int entryIndexMapping[TOP_KEYS][BOTTOM_KEYS];
// stb array
static Entry* entries;

/* ====================================
 * Public functions
 * ==================================== */

void loadDictionary(const char *path) {
    TraceLog(LOG_INFO, "Loading dictionary");
    // instantiate entry index mapping to -1
    memset(entryIndexMapping, -1, sizeof(entryIndexMapping)); 
    
    FILE* fileStream = fopen(path, "r");
    
    if (fileStream == nullptr) {
        TraceLog(LOG_FATAL, "Failed to load mingkwai dictionary!");
    }

    // each buffer stores a line
    char buffer[BUFFER_SIZE] = {};
    // points to the start of each field in the buffer after it is split
    char* fieldPointers[MAX_DICTIONARY_FIELDS] = {};

    // read first line to skip the header
    readFileLine(buffer, BUFFER_SIZE, fileStream);
    // fields: top / bottom / slot / skew / text
    while (!feof(fileStream)) {
        if (!readFileLine(buffer, BUFFER_SIZE, fileStream)) {
            if (ferror(fileStream)) {
                fclose(fileStream);
                TraceLog(LOG_FATAL, "ferror: failed when reading mingkwai"
                    "dictionary, last line read: %s", buffer);
            }
            continue;
        }

        splitBufferOnTabs(fieldPointers, MAX_DICTIONARY_FIELDS, buffer);
        IntPair topKey = parseTwoNumberKey(fieldPointers[0]);
        IntPair bottomKey;
        if (strcmp(fieldPointers[1], "L") == 0) {
            bottomKey = (IntPair){-1, -1};  // represents 'L' / unpressed bottom
        } else {
            bottomKey = parseTwoNumberKey(fieldPointers[1]);
        }
        int entry = parseSingleNumberKey(fieldPointers[2]);
        Skew skew = parseSkew(fieldPointers[3]);
        // copied - must be freed
        const char* glyph = strdup(fieldPointers[4]);  

        if (glyph == nullptr) {
            TraceLog(LOG_FATAL, "Failed to copy glyph from buffer, field=%s "
                "buffer=%s", fieldPointers[4], buffer);
        }

        IntPair keyIdxs = parseIndexesFromKey(topKey, bottomKey);
        
        addEntryToMap(keyIdxs, entry, skew, glyph);
    }

    fclose(fileStream);
    
    TraceLog(LOG_INFO, "Finished loading dictionary. Loaded %d entries.",
        arrlen(entries));
}

/** Given a top and bottom character return the entry for that field. */
const Entry* searchDictionary(char top, char bottom) {
    int topIdx = topCharToIndex(top);
    int bottomIdx = bottomCharToIndex(bottom);
    if (topIdx == -1) {
        return nullptr;
    }
    if (bottomIdx == -1) {
        bottomIdx = BOTTOM_KEYS - 1;  // key no 29 / L
    }
    return &entries[entryIndexMapping[topIdx][bottomIdx]];
}

void unloadDictionary() {
    TraceLog(LOG_INFO, "Unloading dictionary");
    // free each string used in the array
    for (int i = 0; i < arrlen(entries); i++) {
        Entry entry = entries[i];
        for (int slot = 0; slot < OPTIONS_COUNT; slot++) {
            Character glyph = entry.slot[slot];
            if (glyph.glyph != nullptr) {
                free((void*)glyph.glyph);
            }
        }
    }
    // free the array
    arrfree(entries);
    entries = nullptr;
}

void printEntry(const Entry *entry) {
    printf("Entry[ ");
    for (int i = 0; i < OPTIONS_COUNT; i++) {
        printf("%d(%s %c) ", i+1, entry->slot[i].glyph, entry->slot[i].skew);
    }
    printf(" ]");
}

/* ====================================
 * Helpers
 * ==================================== */

/** Parses a skew string into its enum */
Skew parseSkew(char* field) {
    Skew value;
    if (strcmp(field, "LEFT") == 0) value = SKEW_LEFT;
    else if (strcmp(field, "LEFTISH") == 0) value = SKEW_LEFTISH;
    else if (strcmp(field, "RIGHT") == 0) value = SKEW_RIGHT;
    else if (strcmp(field, "TOP") == 0) value = SKEW_TOP;
    else if (strcmp(field, "BOTTOM") == 0) value = SKEW_BOTTOM;
    else value = SKEW_NONE;
    return value;
}

/** Parses a string number as an int */
int parseSingleNumberKey(char* field) {
    errno = 0;
    long num = strtol(field, nullptr, 10);
    if (errno) {
        TraceLog(LOG_FATAL, "Failed to parse int from field %s, errno=%d",
            field, errno);
    }

    if (num < INT_MIN || num > INT_MAX) {
        TraceLog(LOG_WARNING, "Parsed number %dl is not within int bounds,"
            " will clamp.", num);
    }
    return (int)num;
}

/**
 * Takes a string of format N-N, i.e. two numbers separated by a dash and parses
 * to a pair.
 */
IntPair parseTwoNumberKey(char* field) {
    errno = 0;
    char* end = 0;  // will be set by strtol to the character after the parsed number
    
    long first = strtol(field, &end, 10);
    ++end;  // step past the dash
    long second = strtol(end, nullptr, 10);

    if (errno) {
        TraceLog(LOG_FATAL, "Failed to parse pair from field %s, errno=%d", 
            field, errno);
    }
    
    return (IntPair){first, second};
}

/**
 * Parses the top and bottom key codes into a flat index, e.g.
 * - 2-1 = 12
 * - 4-3 = 2
 */
IntPair parseIndexesFromKey(IntPair topKey, IntPair bottomKey) {
    int topIdx = (topKey.x - 1) * TOP_KEYS_PER_ROW + topKey.y - 1;
    int bottomIdx;
    if (bottomKey.x == -1) {
        bottomIdx = BOTTOM_KEYS-1;  // use index 28 (last index) as L
    } else {
        bottomIdx = (bottomKey.x - BOTTOM_KEY_START) * BOTTOM_KEYS_PER_ROW 
            + bottomKey.y - 1;
    }

    return (IntPair){topIdx, bottomIdx};
}

/** 
 * Adds that glyph entry to the map - creating an entry if not present
 * entrySlot is index from 1-8
 */
void addEntryToMap(IntPair idxs, int entrySlot, Skew skew, const char* glyph) {
    int entryLoc = entryIndexMapping[idxs.x][idxs.y];
    if (entryLoc == -1) {
        // create a new entry and set it 
        Entry entry = { 0 };
        entry.slot[entrySlot-1] = (Character){skew, glyph};
        arrpush(entries, entry);
        entryIndexMapping[idxs.x][idxs.y] = arrlen(entries)-1;
    } else {
        Entry* existing = &entries[entryLoc];
        existing->slot[entrySlot-1] = (Character){skew, glyph};
    }
}
