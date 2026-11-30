#include "loader.h"
#include "constants.h"
#include "page.h"
#include "raylib.h"
#include "stb_ds.h"
#include <errno.h>
#include <limits.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#define BUFFER_SIZE 512

typedef struct {
    int x, y;
} IntPair;

void discardRestOfLine(FILE* stream);
int readCleanLine(char* buffer, FILE* stream);
void splitBufferOnTabs(char* buffer, char** fieldPointers, int maxFields);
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
    readCleanLine(buffer, fileStream);
    // fields: top / bottom / slot / skew / text
    while (!feof(fileStream)) {
        if (!readCleanLine(buffer, fileStream)) {
            continue;
        }

        splitBufferOnTabs(buffer, fieldPointers, MAX_DICTIONARY_FIELDS);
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
 * TSV parsing functions
 * ==================================== */

/**
 * Reads a line from stream into buffer, truncated at the length of the buffer,
 * null terminated
 * 
 * @returns 1 if read was successful, 0 otherwise. Throws a fatal error if the
 *          read fails due to an error.
 */
int readCleanLine(char* buffer, FILE* stream) {
    char* result = fgets(buffer, BUFFER_SIZE, stream);
    // if fgets wasn't able to read any bytes it returns NULL and sets feof
    // on file end or ferror on other error
    if (result == nullptr) {
        if (ferror(stream)) {
            TraceLog(LOG_FATAL, "ferror: failed when reading mingkwai"
                "dictionary, last line read: %s", buffer);
        }
        return 0;
    }
    // this is probably never gonna happen but in the 0% case the line is
    // longer than BUFFER_SIZE characters, read through the file and discard
    // the rest of the line
    // strchr: return a pointer to the first occurence of the char, or NULL
    //      if unfound
    if (!strchr(buffer, '\n')) {
        discardRestOfLine(stream);
    }

    // replace the line ending with nulls to terminate the string
    // strcspn: finds the index of the first occurence of any of the characters
    //      in the second string; 
    //      we replace that with null to terminate the stirng there. If the str
    //      doesn't have \r\n, it returns the length of the string (i.e. 
    //      BUFFER_SIZE-1) which makes the operation safe.
    buffer[strcspn(buffer, "\r\n")] = 0;

    return 1;
}

/** Reads and discards the rest of a line in a file */
void discardRestOfLine(FILE* stream) {
    int tempChar;
    do {
        tempChar = fgetc(stream);
    } while (tempChar != '\n' && tempChar != EOF);
}

/**
 * Takes a TSV line buffer, and rewrite the tab characters as nulls, writes the
 * position of each entry into fieldPointers, looks for a maximum of maxFields.
 * 
 * This modifies the buffer and clears fieldPointers.
 */
void splitBufferOnTabs(char* buffer, char** fieldPointers, int maxFields) {
    for (int i = 0; i < maxFields; i++) {
        fieldPointers[i] = nullptr;
    }
    
    char* current = buffer;
    for (int i = 0; i < maxFields; i++) {
        fieldPointers[i] = current;
        char* result = strchr(current, '\t');
        if (result == nullptr) {
            if (i < maxFields-1) TraceLog(LOG_WARNING, "Parsing TSV, found "
                "%d fields, buffer: %s", i+1, buffer);
            break;
        }
        result[0] = '\0';
        
        current = result + 1;
    }
}

/** Parses a skew string into its enum */
Skew parseSkew(char* field) {
    Skew value;
    if (strcmp(field, "LEFT") == 0) value = SKEW_LEFT;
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

/* ====================================
 * Mapping functions for char -> key idx
 * ==================================== */

int topCharToIndex(char top) {
    switch (top) {
        case 'Q': return 0;
        case 'q': return 1;
        case 'w': return 2;
        case 'e': return 3;
        case 'r': return 4;
        case 't': return 5;
        case 'y': return 6;
        case 'u': return 7;
        case 'i': return 8;
        case 'o': return 9;
        case 'p': return 10;
        case 'P': return 11;
        case 'A': return 12;
        case 'a': return 13;
        case 's': return 14;
        case 'd': return 15;
        case 'f': return 16;
        case 'g': return 17;
        case 'h': return 18;
        case 'j': return 19;
        case 'k': return 20;
        case 'l': return 21;
        case 'L': return 22;
        case 'K': return 23;
        case 'X': return 24;
        case 'Z': return 25;
        case 'z': return 26;
        case 'x': return 27;
        case 'c': return 28;
        case 'v': return 29;
        case 'b': return 30;
        case 'n': return 31;
        case 'm': return 32;
        case 'M': return 33;
        case 'N': return 34;
        case 'B': return 35;
        default: return -1;
    }
}

int bottomCharToIndex(char bottom) {
    switch (bottom) {
        case 'W': return 0;
        case 'Q': return 1;
        case 'q': return 2;
        case 'w': return 3;
        case 'e': return 4;
        case 'r': return 5;
        case 't': return 6;
        case 'y': return 7;
        case 'u': return 8;
        case 'i': return 9;
        case 'o': return 10;
        case 'p': return 11;
        case 'P': return 12;
        case 'O': return 13;
        case 'S': return 14;
        case 'A': return 15;
        case 'a': return 16;
        case 's': return 17;
        case 'd': return 18;
        case 'f': return 19;
        case 'g': return 20;
        case 'h': return 21;
        case 'j': return 22;
        case 'k': return 23;
        case 'l': return 24;
        case 'L': return 25;
        case 'K': return 26;
        case 'J': return 27;
        default: return -1;
    }
}
