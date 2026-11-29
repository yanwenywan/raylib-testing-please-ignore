#pragma once

/**
 * Adding a new screen:
 * 
 * in main.c, update unload, load, and the draw loop
 */
typedef enum {
    MENU_SCREEN = 0,
    DOTS_SCREEN,
    SHADER_SCREEN,
    MINGKWAI_SCREEN
} ScreenType ;

/**
 * A generic screen. Each screen is isolated from each other and should only 
 * expose generic functions.
 * 
 * Has methods init, update, draw, unload
 * 
 * Has boolean loaded: default to false. Will be managed by the screen manager.
 * Skip update and draw if loaded is false.
 */
typedef struct {
    void(*init)();
    /** dt: frame time */
    void(*update)(float dt);
    void(*draw)();
    void(*unload)();
    bool loaded;  
} Screen ;

/**
 * Unloads the old screen, loads the new screen, callable globally
 */
void changeScreen(ScreenType screen);
