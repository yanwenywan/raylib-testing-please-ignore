/**
 * Utilities to read from and write to tsvs.
 * 
 * Reading:
 * - readFileLine
 * - splitBufferOnTabs
 * 
 * General reading order:
 *  | char buffer[SIZE] = {};
 *  | char* fields[NUM_FIELDS] = {};
 *  | FILE* fileStream = fopen(path, "r");
 *  | 
 *  | // optional: a readFileLine before the loop to discard a header
 *  | while (!feof(fileStream)) {
 *  |     if (!readFileLine(buffer, SIZE, fileStream)) continue;
 *  |     splitBufferOnTabs(fields, NUM_FIELDS, buffer);
 *  |     // parse fields.
 *  | }
 * 
 * Writing
 * - TODO
 */
#pragma once
#include <stdio.h>

/**
 * Reads a line (up to the buffer size) into the provided charbuffer.
 * Discards the rest of the line.
 * 
 * Returns true on success, false if reading failed (e.g. file end)
 * Will throw a fatal error if reading failed for ferror
 */
bool readFileLine(char* buffer, int bufferSize, FILE* stream);

/**
 * Splits the buffer on tabs and puts pointers to the locations of each field
 * into fields, up to a max numFields. MODIFIES THE BUFFER IN-PLACE, if you need
 * any to persist recommend strdup
 * 
 * If there are not enough fields, the rest will be empty strings
 */
void splitBufferOnTabs(char** fields, int numFields, char* buffer);

/**
 * Writes an array of fields, tab separated, to a file stream, with a new
 * line afterwards. Fields are assumed to NOT include tabs and fields will be
 * unquoted
 * 
 * Returns true on a success, false if writing failed
 */
bool writeTsvLine(const char** fields, int numFields, FILE* stream);

