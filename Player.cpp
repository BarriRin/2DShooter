#include "Player.h"
#include "GameState.h"
#include "ResourceManager.h"
#include "CollisionMap.h"
#include <math.h>

Player::Player() : Player(Vector2(600, 600)) { // Центр карты 1200x1200
}

Player::Player(Vector2 startPos)
    : position(startPos)
    , angle(0.0f)
    , health(100)
    , maxHealth(100)
    , height(20.0f)
    , modelHandle(-1)
    , hasModel(false)
    , currentState(PlayerState::IDLE)
    , currentDirection(::Direction::DOWN)
    , currentFrame(0)
    , lastFrameTime(0)
    , frameRate(150) // 150ms per frame
    , lastPosition(startPos)
    , isMoving(false) {

    // Convert 2D position to 3D
    position3D = Vector3(position.x, FLOOR_Y + height, position.y);

    // Try to load 3D model (optional)
    LoadModel("models/player.x");
}

Player::~Player() {
    if (hasModel && modelHandle != -1) {
        MV1DeleteModel(modelHandle);
    }
}

void Player::Update() {
    // Store last position for movement detection
    lastPosition = position;

    HandleMovement();
    HandleRotation();
    UpdateBounds();
    UpdateState();
    UpdateAnimation();

    // Update 3D position
    position3D.x = position.x;
    position3D.z = position.y;
}

void Player::HandleMovement() {
    Vector2 movement(0, 0);

    // WASD movement
    if (CheckHitKey(KEY_INPUT_W)) movement.y -= 1.0f;
    if (CheckHitKey(KEY_INPUT_S)) movement.y += 1.0f;
    if (CheckHitKey(KEY_INPUT_A)) movement.x -= 1.0f;
    if (CheckHitKey(KEY_INPUT_D)) movement.x += 1.0f;

    // Normalize diagonal movement
    if (movement.Length() > 0) {
        movement = movement.Normalize() * PLAYER_SPEED;
        Vector2 newPosition = position + movement;

        // Проверяем коллизии перед движением
        Vector2 playerSize(30, 30);
        if (!CollisionMap::IsCollisionRect(newPosition, playerSize)) {
            position = newPosition;
            isMoving = true;
            // Update direction based on movement
            UpdateDirection(movement);
        }
        else {
            // Пробуем движение только по одной оси
            Vector2 xOnlyMovement = Vector2(movement.x, 0);
            Vector2 xOnlyPos = position + xOnlyMovement;
            if (!CollisionMap::IsCollisionRect(xOnlyPos, playerSize)) {
                position = xOnlyPos;
                isMoving = true;
                UpdateDirection(xOnlyMovement);
            }
            else {
                Vector2 yOnlyMovement = Vector2(0, movement.y);
                Vector2 yOnlyPos = position + yOnlyMovement;
                if (!CollisionMap::IsCollisionRect(yOnlyPos, playerSize)) {
                    position = yOnlyPos;
                    isMoving = true;
                    UpdateDirection(yOnlyMovement);
                }
                else {
                    isMoving = false;
                }
            }
        }
    }
    else {
        isMoving = false;
    }
}

void Player::HandleRotation() {
    int mouseX, mouseY;
    GetMousePoint(&mouseX, &mouseY);
    angle = atan2(mouseY - position.y, mouseX - position.x);
}

void Player::UpdateBounds() {
    Vector2 playerSize(30, 30); // Размер игрока

    // Ограничиваем границами карты
    if (position.x < 0) position.x = 0;
    if (position.y < 0) position.y = 0;
    if (position.x > CollisionMap::GetMapPixelWidth() - playerSize.x) {
        position.x = CollisionMap::GetMapPixelWidth() - playerSize.x;
    }
    if (position.y > CollisionMap::GetMapPixelHeight() - playerSize.y) {
        position.y = CollisionMap::GetMapPixelHeight() - playerSize.y;
    }

    // Проверяем коллизии с картой
    if (CollisionMap::IsCollisionRect(position, playerSize)) {
        // Возвращаем в безопасную позицию
        Vector2 safePos = CollisionMap::GetSafePosition(position, playerSize);
        SetPosition(safePos);
    }
}

void Player::UpdateState() {
    // Check if player is moving
    if (isMoving) {
        currentState = PlayerState::WALKING;
    }
    // Default to idle
    else {
        currentState = PlayerState::IDLE;
    }
}

void Player::UpdateAnimation() {
    DWORD currentTime = GetNowCount();

    // Update animation frame based on time
    if (currentTime - lastFrameTime >= frameRate) {
        currentFrame++;

        // Wrap around based on current animation
        int maxFrames = GetAnimationFrameCount();
        if (currentFrame >= maxFrames) {
            currentFrame = 0;
        }

        lastFrameTime = currentTime;
    }
}

SpriteType Player::GetCurrentSpriteType() const {
    switch (currentState) {
    case PlayerState::IDLE:
        return SpriteType::PLAYER_IDLE;
    case PlayerState::WALKING:
        return SpriteType::PLAYER_WALK;
    default:
        return SpriteType::PLAYER_IDLE;
    }
}

int Player::GetAnimationFrameCount() const {
    ResourceManager* rm = ResourceManager::GetInstance();
    SpriteInfo* info = rm->GetSpriteInfo(GetCurrentSpriteType());
    return info ? info->frameCount : 1;
}

void Player::Draw() const {
    // Always use sprite-based 3D drawing for 2.5D effect
    Draw3D();
}

void Player::Draw2D() const {
    // Fallback 2D drawing using sprites
    ResourceManager* rm = ResourceManager::GetInstance();
    if (rm) {
        // Draw player sprite using directional frame
        int spriteFrame = (currentState == PlayerState::IDLE) ?
            static_cast<int>(currentDirection) : GetDirectionalFrame();

        rm->DrawSprite(GetCurrentSpriteType(), position, 4.0f, spriteFrame, 0.0f); // NO ROTATION
    }
    else {
        // Ultimate fallback - draw triangle
        float cos_a = cos(angle);
        float sin_a = sin(angle);

        int x1 = position.x + 15 * cos_a;
        int y1 = position.y + 15 * sin_a;
        int x2 = position.x - 10 * cos_a + 8 * sin_a;
        int y2 = position.y - 10 * sin_a - 8 * cos_a;
        int x3 = position.x - 10 * cos_a - 8 * sin_a;
        int y3 = position.y - 10 * sin_a + 8 * cos_a;

        DrawTriangle(x1, y1, x2, y2, x3, y3, GetColor(0, 255, 0), TRUE);
        DrawTriangle(x1, y1, x2, y2, x3, y3, GetColor(0, 200, 0), FALSE);
    }
}

void Player::Draw3D() const {
    ResourceManager* rm = ResourceManager::GetInstance();

    if (rm) {
        // Draw player sprite as 3D billboard using directional frame (NO ROTATION)
        int spriteFrame = (currentState == PlayerState::IDLE) ?
            static_cast<int>(currentDirection) : GetDirectionalFrame();

        rm->DrawSprite3D(GetCurrentSpriteType(), position3D, 4.0f, spriteFrame, 0.0f); // angle = 0.0f

        // Optional: Draw health bar above player using 2D graphics
        if (health < maxHealth) {
            float healthRatio = (float)health / maxHealth;
            int barWidth = 30;
            int barX = (int)position3D.x - barWidth / 2;
            int barY = (int)position3D.z - 30;

            // Background bar
            DrawBox(barX, barY, barX + barWidth, barY + 4, GetColor(100, 0, 0), TRUE);

            // Health bar
            int healthWidth = (int)(barWidth * healthRatio);
            DrawBox(barX, barY, barX + healthWidth, barY + 4, GetColor(0, 255, 0), TRUE);
        }
    }
    else {
        // Fallback to primitive 2D drawing (positioned for 3D space)
        int playerColor = GetColor(0, 255, 0);
        int x = (int)position3D.x;
        int y = (int)position3D.z;

        // Draw player as triangle pointing in direction
        float cos_a = cos(angle);
        float sin_a = sin(angle);

        int x1 = x + (int)(15 * cos_a);
        int y1 = y + (int)(15 * sin_a);
        int x2 = x - (int)(10 * cos_a + 8 * sin_a);
        int y2 = y - (int)(10 * sin_a - 8 * cos_a);
        int x3 = x - (int)(10 * cos_a - 8 * sin_a);
        int y3 = y - (int)(10 * sin_a + 8 * cos_a);

        DrawTriangle(x1, y1, x2, y2, x3, y3, playerColor, TRUE);
    }
}

void Player::SetPosition(Vector2 newPos) {
    position = newPos;
    position3D.x = position.x;
    position3D.z = position.y;
}

void Player::TakeDamage(int damage) {
    health -= damage;
    if (health < 0) health = 0;
}

void Player::Heal(int amount) {
    health += amount;
    if (health > maxHealth) health = maxHealth;
}

bool Player::CheckCollision(Vector2 otherPos, float radius) const {
    Vector2 diff = position - otherPos;
    return diff.Length() < radius + 15.0f; // Player radius ~15
}

void Player::UpdateDirection(Vector2 movement) {
    // Only update direction when actually moving
    if (movement.Length() > 0.1f) {
        // Determine direction based on movement vector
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

int Player::GetDirectionalFrame() const {
    // Calculate sprite sheet index based on direction and frame
    int directionOffset = static_cast<int>(currentDirection) * 4; // 4 frames per direction
    return directionOffset + (currentFrame % 4); // Wrap frame within direction
}

bool Player::LoadModel(const char* filename) {
    // Simplified - no model loading for now
    return false;
}