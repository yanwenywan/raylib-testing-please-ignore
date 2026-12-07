#include "page.h"
#include "stb_ds.h"

void freePage(Page page) {
    arrfree(page.glyphList);
    if (page.savePath != nullptr) {
        free(page.savePath);
    }
}
