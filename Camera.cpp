#define NOMINMAX  // Отключаем макросы min/max из Windows
#include "Camera.h"
#include <algorithm>

Camera::Camera()
    : position(0, 0)
    , target(0, 0)
    , offset(0, 0)
    , deadZoneWidth(192.0f)    // 3 тайла * 64 = 192 пикселя
    , deadZoneHeight(192.0f)   // 3 тайла * 64 = 192 пикселя  
    , followSpeed(0.1f)        // Плавность следования
    , mapSize(1200, 1200)      // Размер карты
    , screenSize(SCREEN_WIDTH, SCREEN_HEIGHT) {
}

void Camera::Initialize(Vector2 initialPos, Vector2 mapBounds) {
    position = initialPos;
    target = initialPos;
    mapSize = mapBounds;

    // Для зума x4 нужно учесть, что видимая область меньше
    float zoomLevel = 4.0f;
    Vector2 viewSize = Vector2(screenSize.x / zoomLevel, screenSize.y / zoomLevel);

    // Центрируем камеру на начальной позиции игрока
    position.x = initialPos.x - viewSize.x / 2;
    position.y = initialPos.y - viewSize.y / 2;

    ClampToMapBounds();
}

void Camera::Update(Vector2 targetPos) {
    // Учитываем зум для расчета центра экрана
    float zoomLevel = 4.0f;
    Vector2 viewSize = Vector2(screenSize.x / zoomLevel, screenSize.y / zoomLevel);

    // Вычисляем центр видимой области в мировых координатах
    Vector2 screenCenter = Vector2(
        position.x + viewSize.x / 2,
        position.y + viewSize.y / 2
    );

    // Проверяем, вышел ли игрок за dead zone
    Vector2 distanceFromCenter = targetPos - screenCenter;
    bool needMoveX = fabs(distanceFromCenter.x) > deadZoneWidth / 2;
    bool needMoveY = fabs(distanceFromCenter.y) > deadZoneHeight / 2;

    // Обновляем цель камеры только если игрок вышел за dead zone
    if (needMoveX || needMoveY) {
        if (needMoveX) {
            if (distanceFromCenter.x > 0) {
                target.x = targetPos.x - deadZoneWidth / 2 - viewSize.x / 2;
            }
            else {
                target.x = targetPos.x + deadZoneWidth / 2 - viewSize.x / 2;
            }
        }

        if (needMoveY) {
            if (distanceFromCenter.y > 0) {
                target.y = targetPos.y - deadZoneHeight / 2 - viewSize.y / 2;
            }
            else {
                target.y = targetPos.y + deadZoneHeight / 2 - viewSize.y / 2;
            }
        }
    }

    // Плавно двигаем камеру к цели
    position.x += (target.x - position.x) * followSpeed;
    position.y += (target.y - position.y) * followSpeed;

    // Ограничиваем камеру границами карты
    ClampToMapBounds();
}

Vector2 Camera::WorldToScreen(Vector2 worldPos) {
    return Vector2(worldPos.x - position.x, worldPos.y - position.y);
}

Vector2 Camera::ScreenToWorld(Vector2 screenPos) {
    return Vector2(screenPos.x + position.x, screenPos.y + position.y);
}

bool Camera::IsVisible(Vector2 worldPos, Vector2 objectSize) {
    Vector2 screenPos = WorldToScreen(worldPos);
    return (screenPos.x + objectSize.x >= 0 &&
        screenPos.x <= screenSize.x &&
        screenPos.y + objectSize.y >= 0 &&
        screenPos.y <= screenSize.y);
}

void Camera::SetPosition(Vector2 pos) {
    position = pos;
    target = pos;
    ClampToMapBounds();
}

void Camera::SetTarget(Vector2 newTarget) {
    target = newTarget;
}

void Camera::SetDeadZone(float width, float height) {
    deadZoneWidth = width;
    deadZoneHeight = height;
}

void Camera::SetFollowSpeed(float speed) {
    followSpeed = std::max(0.01f, std::min(1.0f, speed));
}

void Camera::ClampToMapBounds() {
    // Учитываем зум при ограничении камеры
    float zoomLevel = 4.0f;
    Vector2 viewSize = Vector2(screenSize.x / zoomLevel, screenSize.y / zoomLevel);

    // Не позволяем камере выйти за границы карты
    position.x = (std::max)(0.0f, (std::min)(mapSize.x - viewSize.x, position.x));
    position.y = (std::max)(0.0f, (std::min)(mapSize.y - viewSize.y, position.y));

    // Обновляем цель тоже
    target.x = (std::max)(0.0f, (std::min)(mapSize.x - viewSize.x, target.x));
    target.y = (std::max)(0.0f, (std::min)(mapSize.y - viewSize.y, target.y));
}