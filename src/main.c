#include "menu.h"
#include "mingkwai/mingkwai.h"
#include "raylib.h"
#include "stb_ds.h"
#include "global.h"
#include "dots.h"
#include "fragshadertoy.h"
#include <stdint.h>

void unloadScreen(ScreenType screen);
void loadScreen(ScreenType screen);

static ScreenType current = MENU_SCREEN;

// Screens structs should match the order of ScreenType in global.h
static Screen* screens[] = {
    &menuScreen,
    &dotsScreen,
    &shaderScreen,
    &mingkwaiScreen
};

int main(void) {
    // cd to the executable dir so assets are loaded properly
    ChangeDirectory(GetApplicationDirectory());
    if (!DirectoryExists("assets/") && DirectoryExists("../Resources/assets")) {
        ChangeDirectory("../Resources");  // macos bundled application
    } 
    if (!DirectoryExists("assets")) {
        TraceLog(LOG_FATAL, "Failed to find assets folder in %s, exiting.", 
            GetWorkingDirectory());
        return 1;
    }
    
    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(1600, 1000, "Raylib test window");
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);

    loadScreen(current);

    while (!WindowShouldClose()) {
        screens[current]->update(GetFrameTime());
        screens[current]->draw();
    }

    unloadScreen(current);
    
    CloseWindow();
    return 0;
}

void changeScreen(ScreenType screen) {
    unloadScreen(current);
    current = screen;
    loadScreen(screen);
}

void unloadScreen(ScreenType screen) {
    if (!screens[screen]->loaded) {
        TraceLog(LOG_WARNING, "Called unload on screen %d but screen is marked"
            "as unloaded", screen);
        return;
    }
    screens[screen]->unload();
    screens[screen]->loaded = false;
}

void loadScreen(ScreenType screen) {
    if (screens[screen]->loaded) {
        TraceLog(LOG_WARNING, "Called load on screen %d but screen is marked"
            "as loaded", screen);
        return;
    }
    screens[screen]->init();
    screens[screen]->loaded = true;
}
