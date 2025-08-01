#pragma once
#pragma once
#include "DxLib.h"
#include "GameState.h"

class Bullet {
private:
    Vector2 position;
    Vector3 position3D;
    Vector2 velocity;
    bool active;
    float speed;
    float size;
    int damage;

    // Visual
    int trailLength;
    Vector2 previousPositions[5];

public:
    Bullet();
    Bullet(Vector2 startPos, float angle, float bulletSpeed = BULLET_SPEED);

    void Update();
    void Draw() const;
    void Draw2D() const;
    void Draw3D() const;

    // Getters
    Vector2 GetPosition() const { return position; }
    Vector3 GetPosition3D() const { return position3D; }
    bool IsActive() const { return active; }
    float GetSize() const { return size; }
    int GetDamage() const { return damage; }

    // Game logic
    void Deactivate() { active = false; }

private:
    void UpdateTrail();
    void CheckBounds();
};