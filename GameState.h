#pragma once
#include "DxLib.h"
#include <math.h>

// Game states
enum class GameState {
    MENU,
    PLAYING,
    PAUSED,
    GAME_OVER
};

// Direction enum for sprites (shared between Player and Enemy)
enum class Direction {
    DOWN = 0,  // First row of sprites
    UP = 1,    // Second row  
    LEFT = 2,  // Third row
    RIGHT = 3  // Fourth row
};

// Constants - ÎÁÍÎÂËÅÍÍÛÅ ÑÊÎÐÎÑÒÈ ÄËß ÇÓÌÀ x4
const int SCREEN_WIDTH = 1200;
const int SCREEN_HEIGHT = 900;
const float PLAYER_SPEED = 0.75f; // Çàìåäëåíî â 4 ðàçà (áûëî 3.0f)
const float BULLET_SPEED = 2.0f;  // Çàìåäëåíî â 4 ðàçà (áûëî 8.0f) 
const float ENEMY_SPEED = 0.375f; // Çàìåäëåíî â 4 ðàçà (áûëî 1.5f)

// 2.5D specific constants
const float FLOOR_Y = 0.0f;
const float WALL_HEIGHT = 100.0f;
const float CAMERA_HEIGHT = 50.0f;

// Math structures
struct Vector2 {
    float x, y;
    Vector2(float x = 0, float y = 0) : x(x), y(y) {}
    Vector2 operator+(const Vector2& other) const { return Vector2(x + other.x, y + other.y); }
    Vector2 operator-(const Vector2& other) const { return Vector2(x - other.x, y - other.y); }
    Vector2 operator*(float scalar) const { return Vector2(x * scalar, y * scalar); }
    float Length() const { return sqrt(x * x + y * y); }
    Vector2 Normalize() const {
        float len = Length();
        return len > 0 ? Vector2(x / len, y / len) : Vector2();
    }
};

struct Vector3 {
    float x, y, z;
    Vector3(float x = 0, float y = 0, float z = 0) : x(x), y(y), z(z) {}
    Vector3 operator+(const Vector3& other) const { return Vector3(x + other.x, y + other.y, z + other.z); }
    Vector3 operator-(const Vector3& other) const { return Vector3(x - other.x, y - other.y, z - other.z); }
    Vector3 operator*(float scalar) const { return Vector3(x * scalar, y * scalar, z * scalar); }
};

// Color utilities
inline int GetRGBColor(int r, int g, int b) {
    return GetColor(r, g, b);
}