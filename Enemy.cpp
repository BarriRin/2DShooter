#include "Enemy.h"
#include "GameState.h"
#include "ResourceManager.h"
#include "CollisionMap.h"
#include <math.h>

Enemy::Enemy(Vector2 startPos, EnemyType enemyType)
    : position(startPos)
    , type(enemyType)
    , currentState(EnemyState::IDLE)
    , currentDirection(::Direction::DOWN)
    , active(true)
    , modelHandle(-1)
    , hasModel(false)
    , targetPosition(startPos)
    , lastDirectionChange(0)
    , currentFrame(0)
    , lastFrameTime(0)
    , frameRate(200) // 200ms per frame
    , deathStartTime(0)
    , isDeathAnimationComplete(false)
    , damageStartTime(0)
    , showDamageEffect(false) {

    InitializeByType();

    // Set 3D position
    position3D = Vector3(position.x, FLOOR_Y + size, position.y);

    // No model loading for now - just use sprites
}

Enemy::~Enemy() {
    if (hasModel && modelHandle != -1) {
        MV1DeleteModel(modelHandle);
    }
}

void Enemy::InitializeByType() {
    switch (type) {
    case EnemyType::BASIC:
        health = maxHealth = 1;
        speed = ENEMY_SPEED;
        size = 15.0f;
        frameRate = 300; // Slower animation
        break;
    case EnemyType::FAST:
        health = maxHealth = 1;
        speed = ENEMY_SPEED * 1.5f;
        size = 12.0f;
        frameRate = 100; // Fast animation
        break;
    case EnemyType::TANK:
        health = maxHealth = 3;
        speed = ENEMY_SPEED * 0.7f;
        size = 20.0f;
        frameRate = 400; // Slow, heavy animation
        break;
    case EnemyType::ELITE:
        health = maxHealth = 5;
        speed = ENEMY_SPEED * 1.2f;
        size = 18.0f;
        frameRate = 150; // Moderate animation
        break;
    }
}

void Enemy::Update(Vector2 playerPos) {
    if (!active) return;

    UpdateState();
    UpdateAI(playerPos);
    UpdateMovement();
    UpdateAnimation();
    UpdateBounds();

    // Update 3D position
    position3D.x = position.x;
    position3D.z = position.y;

    // Handle damage effect timing
    if (showDamageEffect && GetNowCount() - damageStartTime > 200) {
        showDamageEffect = false;
    }

    // Check if death animation is complete
    if (currentState == EnemyState::DYING && !isDeathAnimationComplete) {
        DWORD currentTime = GetNowCount();
        DWORD animationDuration = 1000; // 1 second death animation

        if (currentTime - deathStartTime > animationDuration) {
            isDeathAnimationComplete = true;
            active = false; // Now actually remove the enemy
        }
    }
}

void Enemy::UpdateState() {
    if (health <= 0 && currentState != EnemyState::DYING) {
        StartDeathAnimation();
        return;
    }

    if (currentState == EnemyState::DYING) {
        return; // Stay in dying state until animation completes
    }

    if (showDamageEffect) {
        currentState = EnemyState::TAKING_DAMAGE;
        return;
    }

    // Check if moving (simple check based on target vs current position)
    Vector2 diff = targetPosition - position;
    if (diff.Length() > 5.0f) {
        currentState = EnemyState::WALKING;
    }
    else {
        currentState = EnemyState::IDLE;
    }
}

void Enemy::UpdateAI(Vector2 playerPos) {
    if (currentState == EnemyState::DYING) return;

    DWORD currentTime = GetNowCount();

    switch (type) {
    case EnemyType::BASIC:
        // Simple chase AI
        targetPosition = playerPos;
        break;

    case EnemyType::FAST:
    {
        // Aggressive chase with slight prediction
        Vector2 playerDirection = playerPos - position;
        targetPosition = playerPos + playerDirection.Normalize() * 50.0f;
    }
    break;

    case EnemyType::TANK:
    {
        // Slow but persistent chase
        if (currentTime - lastDirectionChange > 1000) {
            targetPosition = playerPos;
            lastDirectionChange = currentTime;
        }
    }
    break;

    case EnemyType::ELITE:
    {
        // Smart AI - tries to flank player
        Vector2 playerDirection = playerPos - position;
        float distance = playerDirection.Length();

        if (distance > 100.0f) {
            // Chase directly when far
            targetPosition = playerPos;
        }
        else {
            // Try to circle around when close
            float angle = atan2(playerDirection.y, playerDirection.x) + sin(currentTime * 0.001f) * 1.5f;
            targetPosition = playerPos + Vector2(cos(angle) * 80.0f, sin(angle) * 80.0f);
        }
    }
    break;
    }
}

void Enemy::UpdateMovement() {
    if (currentState == EnemyState::DYING) return;

    Vector2 direction = (targetPosition - position).Normalize();
    Vector2 movement = direction * speed;
    Vector2 newPosition = position + movement;

    // Проверяем коллизии перед движением
    Vector2 enemySize(size * 2, size * 2);
    if (!CollisionMap::IsCollisionRect(newPosition, enemySize)) {
        // Движение безопасно
        UpdateDirection(movement);
        position = newPosition;
    }
    else {
        // Коллизия! Пробуем обойти препятствие
        // Пробуем движение только по X
        Vector2 xOnlyMovement = Vector2(movement.x, 0);
        Vector2 xOnlyPos = position + xOnlyMovement;
        if (!CollisionMap::IsCollisionRect(xOnlyPos, enemySize)) {
            UpdateDirection(xOnlyMovement);
            position = xOnlyPos;
        }
        // Пробуем движение только по Y
        else {
            Vector2 yOnlyMovement = Vector2(0, movement.y);
            Vector2 yOnlyPos = position + yOnlyMovement;
            if (!CollisionMap::IsCollisionRect(yOnlyPos, enemySize)) {
                UpdateDirection(yOnlyMovement);
                position = yOnlyPos;
            }
            // Если ничего не помогает, пробуем найти обходной путь
            else {
                // Простой алгоритм обхода препятствий
                Vector2 alternativeDirs[4] = {
                    Vector2(1, 0), Vector2(-1, 0), Vector2(0, 1), Vector2(0, -1)
                };

                for (int i = 0; i < 4; i++) {
                    Vector2 altMovement = alternativeDirs[i] * speed * 0.5f;
                    Vector2 altPos = position + altMovement;
                    if (!CollisionMap::IsCollisionRect(altPos, enemySize)) {
                        UpdateDirection(altMovement);
                        position = altPos;
                        break;
                    }
                }
            }
        }
    }
}

void Enemy::UpdateAnimation() {
    DWORD currentTime = GetNowCount();

    // Update animation frame based on time and state
    if (currentTime - lastFrameTime >= frameRate) {
        if (currentState == EnemyState::DYING) {
            // Death animation plays once
            if (currentFrame < GetAnimationFrameCount() - 1) {
                currentFrame++;
            }
            // Stay on last frame until cleanup
        }
        else {
            // Loop other animations within 4 frames per direction
            currentFrame++;
            if (currentFrame >= 4) {
                currentFrame = 0;
            }
        }

        lastFrameTime = currentTime;
    }
}

void Enemy::UpdateBounds() {
    // Проверяем коллизии с картой
    Vector2 enemySize(size * 2, size * 2);

    if (CollisionMap::IsCollisionRect(position, enemySize)) {
        // Возвращаем в безопасную позицию
        Vector2 safePos = CollisionMap::GetSafePosition(position, enemySize);
        SetPosition(safePos);
    }

    // Деактивируем врага если он далеко за границами карты
    const int margin = 200;
    if (position.x < -margin || position.x > CollisionMap::GetMapPixelWidth() + margin ||
        position.y < -margin || position.y > CollisionMap::GetMapPixelHeight() + margin) {
        active = false;
    }
}

SpriteType Enemy::GetCurrentSpriteType() const {
    switch (type) {
    case EnemyType::BASIC:
        switch (currentState) {
        case EnemyState::IDLE:
        case EnemyState::WALKING:
            return SpriteType::ENEMY_BASIC_WALK; // Use walk for both idle and walking
        case EnemyState::DYING:
            return SpriteType::ENEMY_BASIC_DEATH;
        default:
            return SpriteType::ENEMY_BASIC_IDLE;
        }

    case EnemyType::FAST:
        switch (currentState) {
        case EnemyState::IDLE:
        case EnemyState::WALKING:
            return SpriteType::ENEMY_FAST_WALK;
        case EnemyState::DYING:
            return SpriteType::ENEMY_FAST_DEATH;
        default:
            return SpriteType::ENEMY_FAST_IDLE;
        }

    case EnemyType::TANK:
        switch (currentState) {
        case EnemyState::IDLE:
        case EnemyState::WALKING:
            return SpriteType::ENEMY_TANK_WALK;
        case EnemyState::TAKING_DAMAGE:
            return SpriteType::ENEMY_TANK_DAMAGE;
        case EnemyState::DYING:
            return SpriteType::ENEMY_TANK_DEATH;
        default:
            return SpriteType::ENEMY_TANK_IDLE;
        }

    case EnemyType::ELITE:
        switch (currentState) {
        case EnemyState::IDLE:
        case EnemyState::WALKING:
            return SpriteType::ENEMY_ELITE_WALK;
        case EnemyState::ATTACKING:
            return SpriteType::ENEMY_ELITE_ATTACK;
        case EnemyState::DYING:
            return SpriteType::ENEMY_ELITE_DEATH;
        default:
            return SpriteType::ENEMY_ELITE_IDLE;
        }

    default:
        return SpriteType::ENEMY_BASIC_IDLE;
    }
}

int Enemy::GetAnimationFrameCount() const {
    ResourceManager* rm = ResourceManager::GetInstance();
    SpriteInfo* info = rm->GetSpriteInfo(GetCurrentSpriteType());
    return info ? info->frameCount : 1;
}

void Enemy::StartDeathAnimation() {
    currentState = EnemyState::DYING;
    currentFrame = 0;
    deathStartTime = GetNowCount();
    isDeathAnimationComplete = false;
}

void Enemy::StartDamageEffect() {
    if (type == EnemyType::TANK) { // Only tanks have damage animation
        showDamageEffect = true;
        damageStartTime = GetNowCount();
    }
}

void Enemy::SetPosition(Vector2 newPos) {
    position = newPos;
    position3D.x = position.x;
    position3D.z = position.y;
}

void Enemy::Draw() const {
    if (!active) return;
    Draw3D();
}

void Enemy::Draw2D() const {
    if (!active) return;

    ResourceManager* rm = ResourceManager::GetInstance();
    if (rm) {
        // Draw enemy sprite
        rm->DrawSprite(GetCurrentSpriteType(), position, 4.0f, currentFrame);

        // Draw health indicator for tanks
        if (type == EnemyType::TANK && health < maxHealth && currentState != EnemyState::DYING) {
            int barWidth = size * 2;
            int barHeight = 4;
            int barX = position.x - barWidth / 2;
            int barY = position.y - size - 10;

            // Background
            DrawBox(barX, barY, barX + barWidth, barY + barHeight, GetColor(100, 0, 0), TRUE);

            // Health
            int healthWidth = (barWidth * health) / maxHealth;
            DrawBox(barX, barY, barX + healthWidth, barY + barHeight, GetColor(0, 255, 0), TRUE);
        }
    }
    else {
        // Fallback to primitive drawing
        int color = GetTypeColor();
        DrawCircle(position.x, position.y, size, color, TRUE);
        DrawCircle(position.x, position.y, size, GetColor(100, 0, 0), FALSE);
    }
}

void Enemy::Draw3D() const {
    if (!active) return;

    ResourceManager* rm = ResourceManager::GetInstance();
    if (rm) {
        // Draw enemy sprite with proper directional frame
        int spriteFrame;
        if (currentState == EnemyState::DYING) {
            spriteFrame = currentFrame; // Death animation uses simple frame sequence
        }
        else if (currentState == EnemyState::IDLE) {
            spriteFrame = static_cast<int>(currentDirection); // Use direction frame for idle
        }
        else {
            spriteFrame = GetDirectionalFrame(); // Use directional animation for walking
        }

        rm->DrawSprite3D(GetCurrentSpriteType(), position3D, 4.0f, spriteFrame, 0.0f);

        // Draw health bar for tanks (positioned in 2D)
        if (type == EnemyType::TANK && health < maxHealth && currentState != EnemyState::DYING) {
            float healthRatio = (float)health / maxHealth;
            int barWidth = (int)(size * 2);
            int barX = (int)position3D.x - barWidth / 2;
            int barY = (int)position3D.z - (int)size - 15;

            // Background bar
            DrawBox(barX, barY, barX + barWidth, barY + 4, GetColor(100, 0, 0), TRUE);

            // Health bar
            int healthWidth = (int)(barWidth * healthRatio);
            DrawBox(barX, barY, barX + healthWidth, barY + 4, GetColor(0, 255, 0), TRUE);
        }
    }
    else {
        // Fallback to primitive 2D drawing positioned for 3D
        int x = (int)position3D.x;
        int y = (int)position3D.z;
        int color = GetTypeColor();
        int radius = (int)size;

        switch (type) {
        case EnemyType::BASIC:
            DrawCircle(x, y, radius, color, TRUE);
            DrawCircle(x, y, radius, GetColor(100, 0, 0), FALSE);
            break;
        case EnemyType::FAST:
            // Draw as diamond shape
            DrawBox(x - radius, y - radius / 2, x + radius, y + radius / 2, color, TRUE);
            DrawBox(x - radius / 2, y - radius, x + radius / 2, y + radius, color, TRUE);
            break;
        case EnemyType::TANK:
        case EnemyType::ELITE:
            DrawBox(x - radius, y - radius, x + radius, y + radius, color, TRUE);
            DrawBox(x - radius, y - radius, x + radius, y + radius, GetColor(100, 0, 0), FALSE);
            break;
        }
    }
}

void Enemy::TakeDamage(int damage) {
    health -= damage;
    StartDamageEffect(); // Show damage effect

    if (health <= 0) {
        // Start death animation but keep active for rendering
        StartDeathAnimation();
        // Don't set active = false immediately, let animation play
    }
}

bool Enemy::CheckCollisionWithPlayer(Vector2 playerPos) const {
    if (!active || currentState == EnemyState::DYING) return false;
    Vector2 diff = position - playerPos;
    return diff.Length() < (size + 15.0f); // 15 is player radius
}

bool Enemy::CheckCollisionWithBullet(Vector2 bulletPos, float bulletRadius) const {
    if (!active || currentState == EnemyState::DYING) return false; // Can't hit dying enemies
    Vector2 diff = position - bulletPos;
    return diff.Length() < (size + bulletRadius);
}

void Enemy::UpdateDirection(Vector2 movement) {
    // Only update direction when actually moving
    if (movement.Length() > 0.1f) {
        if (fabs(movement.x) > fabs(movement.y)) {
            // Horizontal movement is stronger
            if (movement.x > 0) {
                currentDirection = ::Direction::RIGHT;
            }
            else {
                currentDirection = ::Direction::LEFT;
            }
        }
        else {
            // Vertical movement is stronger
            if (movement.y > 0) {
                currentDirection = ::Direction::DOWN;
            }
            else {
                currentDirection = ::Direction::UP;
            }
        }
    }
    // When not moving, keep the last direction
}

int Enemy::GetDirectionalFrame() const {
    // Calculate sprite sheet index based on direction and frame
    int directionOffset = static_cast<int>(currentDirection) * 4; // 4 frames per direction
    return directionOffset + (currentFrame % 4); // Wrap frame within direction
}

bool Enemy::LoadModel(const char* filename) {
    // Simplified - no model loading for now
    return false;
}

int Enemy::GetTypeColor() const {
    switch (type) {
    case EnemyType::BASIC:
        return GetColor(255, 0, 0);
    case EnemyType::FAST:
        return GetColor(255, 100, 0);
    case EnemyType::TANK:
        return GetColor(150, 0, 0);
    case EnemyType::ELITE:
        return GetColor(0, 150, 0);
    default:
        return GetColor(255, 0, 0);
    }
}