#pragma once
#include "DxLib.h"
#include "GameState.h"

class BackgroundMap {
private:
    int backgroundTexture;
    bool initialized;
    static const float ZOOM_LEVEL; // Уровень зума

public:
    BackgroundMap();
    ~BackgroundMap();

    // Инициализация
    bool Initialize(const TCHAR* backgroundFile = TEXT("assets/map_background.png"));
    void Shutdown();

    // Отрисовка карты с учетом позиции камеры
    void Draw(Vector2 cameraPos);

    // Проверка границ карты
    bool IsInBounds(Vector2 worldPos);
    Vector2 ClampToBounds(Vector2 position, Vector2 objectSize);

    // Константы
    static const int MAP_SIZE = 1200; // 1200x1200 пикселей
};