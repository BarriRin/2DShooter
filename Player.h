#pragma once
#include "DxLib.h"
#include "GameState.h"

// Forward declaration to avoid circular dependency
class ResourceManager;
enum class SpriteType;

enum class PlayerState {
    IDLE,
    WALKING
};

class Player {
private:
    Vector2 position;
    Vector3 position3D;
    float angle;
    int health;
    int maxHealth;
    float height;

    // Animation system
    PlayerState currentState;
    Direction currentDirection;  // Uses Direction from GameState.h
    int currentFrame;
    DWORD lastFrameTime;
    int frameRate;

    // Movement
    Vector2 lastPosition;
    bool isMoving;

    // Visual
    int modelHandle;
    bool hasModel;

public:
    Player();
    Player(Vector2 startPos);
    ~Player();

    void Update();
    void Draw() const;
    void Draw2D() const;
    void Draw3D() const;

    // Getters
    Vector2 GetPosition() const { return position; }
    Vector3 GetPosition3D() const { return position3D; }
    float GetAngle() const { return angle; }
    int GetHealth() const { return health; }
    int GetMaxHealth() const { return maxHealth; }

    // Setters
    void SetPosition(Vector2 newPos);  // днаюбкемн

    // Game logic
    void TakeDamage(int damage);
    void Heal(int amount);
    bool IsAlive() const { return health > 0; }

    // Collision
    bool CheckCollision(Vector2 otherPos, float radius) const;

private:
    void HandleMovement();
    void HandleRotation();
    void UpdateBounds();
    void UpdateAnimation();
    void UpdateState();

    // Animation helpers
    SpriteType GetCurrentSpriteType() const;
    int GetAnimationFrameCount() const;
    int GetDirectionalFrame() const;
    void UpdateDirection(Vector2 movement);
    bool LoadModel(const char* filename);
};