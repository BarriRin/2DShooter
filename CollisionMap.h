#pragma once
#include "GameState.h"
#include <vector>

class CollisionMap {
private:
    static const int TILE_SIZE = 16;
    static std::vector<std::vector<bool>> collisionGrid;
    static int mapWidth;
    static int mapHeight;
    static bool initialized;

public:
    // Инициализация из CSV файла
    static bool Initialize(const TCHAR* csvFilename = TEXT("assets/collision.csv"));
    static void Shutdown();

    // Проверка коллизий
    static bool IsCollision(int tileX, int tileY);
    static bool IsCollision(Vector2 worldPos);
    static bool IsCollisionRect(Vector2 worldPos, Vector2 size);

    // Линия видимости для пуль
    static bool LineOfSight(Vector2 from, Vector2 to);

    // Получение безопасной позиции
    static Vector2 GetSafePosition(Vector2 desiredPos, Vector2 objectSize);

    // Преобразование координат
    static Vector2 WorldToTile(Vector2 worldPos);
    static Vector2 TileToWorld(int tileX, int tileY);

    // Getters
    static int GetMapWidth() { return mapWidth; }
    static int GetMapHeight() { return mapHeight; }
    static int GetTileSize() { return TILE_SIZE; }
    static int GetMapPixelWidth() { return mapWidth * TILE_SIZE; }
    static int GetMapPixelHeight() { return mapHeight * TILE_SIZE; }
    static bool IsInitialized() { return initialized; }

    // Отладка
    static void PrintDebugInfo();

private:
    // Вспомогательные функции
    static bool LoadFromCSV(const TCHAR* filename);
};