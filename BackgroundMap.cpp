#define NOMINMAX  // Отключаем макросы min/max из Windows
#include "BackgroundMap.h"
#include <algorithm>
#include <iostream>

// Уровень зума - чем больше, тем ближе камера
const float BackgroundMap::ZOOM_LEVEL = 4.0f;

BackgroundMap::BackgroundMap()
    : backgroundTexture(-1)
    , initialized(false) {
}

BackgroundMap::~BackgroundMap() {
    Shutdown();
}

bool BackgroundMap::Initialize(const TCHAR* backgroundFile) {
    Shutdown();

    // Загружаем PNG карту
    backgroundTexture = LoadGraph(backgroundFile);

    if (backgroundTexture == -1) {
        std::cout << "Warning: Could not load background map: " << backgroundFile << std::endl;

        // Создаем простую fallback текстуру
        backgroundTexture = MakeScreen(MAP_SIZE, MAP_SIZE, TRUE);
        if (backgroundTexture != -1) {
            SetDrawScreen(backgroundTexture);
            ClearDrawScreen();

            // Рисуем простую травяную текстуру с сеткой
            for (int y = 0; y < MAP_SIZE; y += 64) {
                for (int x = 0; x < MAP_SIZE; x += 64) {
                    int grassColor = GetColor(34 + (x + y) % 20, 139 + (x + y) % 15, 34);
                    DrawBox(x, y, x + 64, y + 64, grassColor, TRUE);

                    // Добавляем границы тайлов для отладки
                    DrawBox(x, y, x + 64, y + 64, GetColor(0, 100, 0), FALSE);
                }
            }

            SetDrawScreen(DX_SCREEN_BACK);
        }
    }

    initialized = (backgroundTexture != -1);

    if (initialized) {
        std::cout << "BackgroundMap initialized successfully" << std::endl;
    }

    return initialized;
}

void BackgroundMap::Shutdown() {
    if (backgroundTexture != -1) {
        DeleteGraph(backgroundTexture);
        backgroundTexture = -1;
    }
    initialized = false;
}

void BackgroundMap::Draw(Vector2 cameraPos) {
    if (!initialized || backgroundTexture == -1) return;

    // ПРАВИЛЬНЫЙ ПОДХОД - показываем часть карты, а не масштабируем всю
    const float ZOOM_LEVEL = 4.0f;

    // Размер области карты которую мы видим (в пикселях исходной карты)
    int viewWidth = (int)(SCREEN_WIDTH / ZOOM_LEVEL);   // 300 пикселей карты
    int viewHeight = (int)(SCREEN_HEIGHT / ZOOM_LEVEL); // 225 пикселей карты

    // Левый верхний угол области на карте (центрируем камеру)
    int srcX = (int)(cameraPos.x - viewWidth / 2);
    int srcY = (int)(cameraPos.y - viewHeight / 2);

    // Ограничиваем границами карты
    srcX = (std::max)(0, (std::min)(srcX, MAP_SIZE - viewWidth));
    srcY = (std::max)(0, (std::min)(srcY, MAP_SIZE - viewHeight));

    // Рисуем ЧАСТЬ карты на весь экран (это и есть зум)
    DrawRectExtendGraph(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT,
        srcX, srcY, srcX + viewWidth, srcY + viewHeight,
        backgroundTexture, TRUE);
}

bool BackgroundMap::IsInBounds(Vector2 worldPos) {
    return worldPos.x >= 0 && worldPos.x < MAP_SIZE &&
        worldPos.y >= 0 && worldPos.y < MAP_SIZE;
}

Vector2 BackgroundMap::ClampToBounds(Vector2 position, Vector2 objectSize) {
    Vector2 clampedPos = position;

    // Ограничиваем позицию границами карты с учетом размера объекта
    clampedPos.x = std::max(0.0f, std::min(clampedPos.x, (float)(MAP_SIZE - objectSize.x)));
    clampedPos.y = std::max(0.0f, std::min(clampedPos.y, (float)(MAP_SIZE - objectSize.y)));

    return clampedPos;
}