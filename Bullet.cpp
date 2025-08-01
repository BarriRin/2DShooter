#include "Bullet.h"
#include <math.h>

Bullet::Bullet() : active(false) {
}

Bullet::Bullet(Vector2 startPos, float angle, float bulletSpeed)
    : position(startPos)  // Start FROM PLAYER POSITION, not center screen
    , active(true)
    , speed(bulletSpeed)
    , size(3.0f)
    , damage(1)
    , trailLength(0) {

    // Calculate velocity towards mouse cursor
    velocity = Vector2(cos(angle) * speed, sin(angle) * speed);

    // Set 3D position
    position3D = Vector3(position.x, FLOOR_Y + 10.0f, position.y);

    // Initialize trail
    for (int i = 0; i < 5; i++) {
        previousPositions[i] = position;
    }
}

void Bullet::Update() {
    if (!active) return;

    // Update trail
    UpdateTrail();

    // Move bullet
    position = position + velocity;

    // Update 3D position
    position3D.x = position.x;
    position3D.z = position.y;

    // Check bounds
    CheckBounds();
}

void Bullet::UpdateTrail() {
    // Shift trail positions
    for (int i = 4; i > 0; i--) {
        previousPositions[i] = previousPositions[i - 1];
    }
    previousPositions[0] = position;
    if (trailLength < 5) trailLength++;
}

void Bullet::CheckBounds() {
    if (position.x < -50 || position.x > SCREEN_WIDTH + 50 ||
        position.y < -50 || position.y > SCREEN_HEIGHT + 50) {
        active = false;
    }
}

void Bullet::Draw() const {
    if (!active) return;
    Draw3D(); // Always use 3D for 2.5D effect
}

void Bullet::Draw2D() const {
    if (!active) return;

    // Draw trail
    for (int i = 1; i < trailLength; i++) {
        int alpha = 255 - (i * 50);
        if (alpha < 0) alpha = 0;
        int color = GetColor(255, 255 - i * 30, 0);
        DrawCircle((int)previousPositions[i].x, (int)previousPositions[i].y, (int)(size - i), color, TRUE);
    }

    // Draw bullet
    DrawCircle((int)position.x, (int)position.y, (int)size, GetColor(255, 255, 0), TRUE);
    DrawCircle((int)position.x, (int)position.y, (int)size, GetColor(255, 200, 0), FALSE);
}

void Bullet::Draw3D() const {
    if (!active) return;

    // Draw bullet as simple 2D circle for now (until we have bullet sprites)
    DrawCircle((int)position3D.x, (int)position3D.z, (int)size, GetColor(255, 255, 0), TRUE);
    DrawCircle((int)position3D.x, (int)position3D.z, (int)size, GetColor(255, 200, 0), FALSE);

    // Draw trail effect
    for (int i = 1; i < trailLength; i++) {
        int alpha = 255 - (i * 50);
        if (alpha < 0) alpha = 0;
        int trailColor = GetColor(255, 255 - i * 30, 0);
        float trailSize = size - i * 0.5f;
        if (trailSize > 0) {
            DrawCircle((int)previousPositions[i].x, (int)previousPositions[i].y, (int)trailSize, trailColor, TRUE);
        }
    }
}