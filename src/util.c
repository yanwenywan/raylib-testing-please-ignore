#include "util.h"
#include "raylib.h"
#include <math.h>

#define EPSILON 0.001f  // a very small number for floating point checks

float calculateScreenZoom(int worldWidth, int worldHeight) {
    int screenWidth = GetScreenWidth();
    int screenHeight = GetScreenHeight();

    float widthRatio = (float)screenWidth / (float)worldWidth;
    float heightRatio = (float)screenHeight / (float)worldHeight;

    return fmaxf(widthRatio, heightRatio);
}

float calculateScreenZoomMin(int worldWidth, int worldHeight) {
    int screenWidth = GetScreenWidth();
    int screenHeight = GetScreenHeight();

    float widthRatio = (float)screenWidth / (float)worldWidth;
    float heightRatio = (float)screenHeight / (float)worldHeight;

    return fminf(widthRatio, heightRatio);
}

Vector2 calculteScreenResizeOffset(int worldWidth, int worldHeight) {
    float zoomRatio = calculateScreenZoomMin(worldWidth, worldHeight);
    float widthDiff = GetScreenWidth() - worldWidth * zoomRatio;
    widthDiff = widthDiff < 0 ? -widthDiff : widthDiff;
    float heightDiff = GetScreenHeight() - worldHeight * zoomRatio;
    heightDiff = heightDiff < 0 ? -heightDiff : heightDiff;

    // due to the zoom, one of these will be zero (near zero)
    if (widthDiff < EPSILON) {
        return (Vector2){0.0f, heightDiff/2.0f};
    } else if (heightDiff < EPSILON) {
        return (Vector2){widthDiff/2.0f, 0.0f};
    } else {
        return (Vector2){0};
    }
}

Camera2D initialiseScaledCamera(int worldWidth, int worldHeight) {
    Camera2D camera = {
        (Vector2){0, 0},
        (Vector2){0, 0},
        0.0f,
        calculateScreenZoom(worldWidth, worldHeight)
    };
    return camera;
}

Vector2 getMousePosWorld(Camera2D camera) {
    Vector2 mouseScreenPos = GetMousePosition();
    Vector2 mouseWorldPos = GetScreenToWorld2D(mouseScreenPos, camera);
    return mouseWorldPos;
}

Vector2 getMousePositionInvertedY() {
    Vector2 mousePos = GetMousePosition();
    mousePos.y = GetScreenHeight() - mousePos.y;
    return mousePos;
}

Vector2 getScreenSize() {
    return (Vector2){(float)GetScreenWidth(), (float)GetScreenHeight()};
}

Rectangle rectFromVecVec(Vector2 xy, Vector2 wh) {
    return (Rectangle){ xy.x, xy.y, wh.x, wh.y };
}

bool checkRectInRect(Rectangle a, Rectangle b) {
    return a.x >= b.x && a.x + a.width <= b.x + b.width 
        && a.y >= b.y && a.y + a.height <= b.y + b.height;
}
