#pragma once
#include "raylib.h"

/** First possible (x,y) cursor position that is on-grid and within margin */
Vector2 pageStartLoc();

/** Last possible (x,y) cursor position that is on-grid and within margin */
Vector2 pageEndLoc();

/**
 * Maps a character from the keyboard to its mingkwai top key index. Returns -1 
 * on no match.
 */
int topCharToIndex(char top);

/**
 * Maps a character from the keyboard to its mingkwai bottom key index. Returns
 * -1 on no match.
 */
int bottomCharToIndex(char bottom);
