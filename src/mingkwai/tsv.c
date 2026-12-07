#include "tsv.h"
#include "raylib.h"
#include <errno.h>
#include <stdio.h>
#include <string.h>

static void discardRestOfLine(FILE* stream);

bool readFileLine(char* buffer, int bufferSize, FILE* stream) {
    char* result = fgets(buffer, bufferSize, stream);
    // if fgets wasn't able to read any bytes it returns NULL and sets feof
    // on file end or ferror on other error
    if (result == nullptr) {
        return false;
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

    return true;
}

void splitBufferOnTabs(char** fields, int numFields, char* buffer) {
    for (int i = 0; i < numFields; i++) {
        fields[i] = nullptr;
    }
    
    char* current = buffer;
    for (int i = 0; i < numFields; i++) {
        fields[i] = current;
        char* result = strchr(current, '\t');
        if (result == nullptr) {
            if (i < numFields-1) TraceLog(LOG_WARNING, "Parsing TSV, found "
                "%d fields, buffer: %s", i+1, buffer);
            break;
        }
        result[0] = '\0';
        
        current = result + 1;
    }
}

bool writeTsvLine(const char **fields, int numFields, FILE *stream) {
    if (numFields < 1 || fields == nullptr || stream == nullptr) {
        TraceLog(LOG_ERROR, "Tried to write but found invalid inputs: "
            "[numFields: %d] [fields: %x] [stream: %x]",
            numFields, fields, stream);
        return false;
    }
    for (int i = 0; i < numFields; i++) {
        // strpbrk: searchs for the first occurence of any character in that
        // set
        if (fields[i] == nullptr || strpbrk(fields[i], "\r\n\t")) {
            TraceLog(LOG_ERROR, "Whilst writing field %d found null or "
                "malformed field: %s", 
                fields[i] == nullptr ? "[NULL]" : fields[i]);
            return false;
        }
    }

    for (int i = 0; i < numFields; i++) {
        int result;
        if (i != 0) {  // puts a tab before if not the first field
            result = fputc('\t', stream);
        }
        result = fputs(fields[i], stream);

        if (result == EOF) {
            TraceLog(LOG_ERROR, "Failed whilst writing field %s to file, "
                "errno: %d", fields[i], errno);
            return false;
        }
    }
    int result = fputc('\n', stream);
    if (result == EOF) {
        TraceLog(LOG_ERROR, "Failed when writing end of line, errno: %d", errno);
    }

    return true;
}

// ======================================================

/** Reads to the end of the line (or file) and discard it */
static void discardRestOfLine(FILE* stream) {
    int tempChar;
    do {
        tempChar = fgetc(stream);
    } while (tempChar != '\n' && tempChar != EOF);
}
