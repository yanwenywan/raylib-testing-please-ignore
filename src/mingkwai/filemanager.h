// all the functions to do with saving, loading, and exporting pages

#pragma once
#include "mingkwai/page.h"
#include "nfd.h"

/**
 * Opens the file picker to save a page, updates the page's save path to the
 * new path as well as saving page data. Frees the page's old save path if
 * exists
 */
nfdresult_t pageSaveAs(Page* page);

/**
 * Opens the file picker to load a page. Returns a new page and stores the result
 * to outResult. If loading fails, return a zeroed page struct.
 */
Page pageLoadDialog(nfdresult_t* outResult);

/**
 * Shows the file picker to export a page to a specific location, then exports it
 */
nfdresult_t pageExportDialog(const Page* page);

/**
 * Saves a page to a path, returning the success result. Always return false if
 * page has no saved path
 */
bool pageSave(const Page* page);

/**
 * Loads a page from a path and returns it. Remember to free the old page after!
 * 
 * If fails, writes false to result and returns a zeroed page struct. 
 * Check this before doing anything.
 */
Page pageLoad(char* path, bool* outResult);

/**
 * Exports the page to the path as an image, expects the path to already have
 * an extension
 */
bool pageExport(const Page* page, const char* path);
