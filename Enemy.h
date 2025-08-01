#pragma once
#include "DxLib.h"
#include "GameState.h"

// Forward declaration to avoid circular dependency  
class ResourceManager;
enum class SpriteType;

enum class EnemyType {
    BASIC,   // Old slime with eye
    FAST,    // Red heart  
    TANK,    // Blue slime with damage animation
    ELITE    // Green robot (for future waves)
};

enum class EnemyState {
    IDLE,
    WALKING,
    ATTACKING,
    TAKING_DAMAGE,
    DYING
};

class Enemy {
private:
    Vector2 position;
    Vector3 position3D;
    EnemyType type;
    EnemyState currentState;
    Direction currentDirection;  // Uses Direction from GameState.h
    int health;
    int maxHealth;
    float speed;
    float size;
    bool active;

    // Animation system
    int currentFrame;
    DWORD lastFrameTime;
    int frameRate;
    DWORD deathStartTime;
    bool isDeathAnimationComplete;

    // Damage animation
    DWORD damageStartTime;
    bool showDamageEffect;

    // Visual
    int modelHandle;
    bool hasModel;

    // AI
    Vector2 targetPosition;
    float lastDirectionChange;

public:
    Enemy(Vector2 startPos, EnemyType enemyType = EnemyType::BASIC);
    ~Enemy();

    void Update(Vector2 playerPos);
    void Draw() const;
    void Draw2D() const;
    void Draw3D() const;

    // Getters
    Vector2 GetPosition() const { return position; }
    Vector3 GetPosition3D() const { return position3D; }
    bool IsActive() const { return active; }
    EnemyType GetType() const { return type; }
    EnemyState GetState() const { return currentState; }
    float GetSize() const { return size; }
    int GetHealth() const { return health; }

    // Setters
    void SetPosition(Vector2 newPos);  // днаюбкемн

    // Game logic
    void TakeDamage(int damage);
    void Destroy() { active = false; }
    bool CheckCollisionWithPlayer(Vector2 playerPos) const;
    bool CheckCollisionWithBullet(Vector2 bulletPos, float bulletRadius = 3.0f) const;

private:
    void InitializeByType();
    void UpdateAI(Vector2 playerPos);
    void UpdateMovement();
    void UpdateBounds();
    void UpdateAnimation();
    void UpdateState();

    // Animation helpers
    SpriteType GetCurrentSpriteType() const;
    int GetAnimationFrameCount() const;
    int GetDirectionalFrame() const;
    void UpdateDirection(Vector2 movement);
    void StartDeathAnimation();
    void StartDamageEffect();
    bool LoadModel(const char* filename);
    int GetTypeColor() const;
};