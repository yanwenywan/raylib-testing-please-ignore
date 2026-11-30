#pragma once
#include "page.h"

/**
 * One mingkwai character stored in memory
 */
typedef struct s_character {
    Skew skew;
    const char* glyph;
} Character;

/**
 * One entry of up to 8 possible inputs
 * 
 * Contains an array of eight Character (skew, const char* glyph) slots,
 * which can be null.
 */
typedef struct s_entry {
    Character slot[8];
} Entry;


/** Loads the mingkwai table. */
void loadDictionary(const char* path);

void unloadDictionary();

/** Finds an entry in the dictionary, returns NULL if top/bottom is invalid */
const Entry* searchDictionary(char top, char bottom);

/** Prints an entry using printf to debug (no newline) */
void printEntry(const Entry* entry);

