#pragma once
#pragma once
#include "GameState.h"

class Camera {
private:
    Vector2 position;      // Позиция камеры в мире
    Vector2 target;        // Цель для следования
    Vector2 offset;        // Смещение от цели

    // Dead zone - зона в которой игрок может двигаться без движения камеры
    float deadZoneWidth;
    float deadZoneHeight;

    // Плавность следования
    float followSpeed;

    // Ограничения карты
    Vector2 mapSize;
    Vector2 screenSize;

public:
    Camera();

    void Initialize(Vector2 initialPos, Vector2 mapBounds);
    void Update(Vector2 targetPos);

    // Преобразование координат
    Vector2 WorldToScreen(Vector2 worldPos);
    Vector2 ScreenToWorld(Vector2 screenPos);

    // Проверка видимости
    bool IsVisible(Vector2 worldPos, Vector2 objectSize);

    // Управление камерой
    void SetPosition(Vector2 pos);
    void SetTarget(Vector2 target);
    void SetDeadZone(float width, float height);
    void SetFollowSpeed(float speed);

    // Getters
    Vector2 GetPosition() const { return position; }
    Vector2 GetTarget() const { return target; }

private:
    void ClampToMapBounds();
};