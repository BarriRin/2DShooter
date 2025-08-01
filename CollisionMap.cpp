#define NOMINMAX  // Отключаем макросы min/max из Windows
#include "CollisionMap.h"
#include <fstream>
#include <sstream>
#include <string>
#include <iostream>
#include <algorithm>

// Статические переменные
std::vector<std::vector<bool>> CollisionMap::collisionGrid;
int CollisionMap::mapWidth = 0;
int CollisionMap::mapHeight = 0;
bool CollisionMap::initialized = false;

bool CollisionMap::Initialize(const TCHAR* csvFilename) {
    Shutdown(); // Очистка предыдущих данных

    if (!LoadFromCSV(csvFilename)) {
        // Создаем пустую карту как fallback
        mapWidth = 75;
        mapHeight = 75;
        collisionGrid.resize(mapHeight);
        for (int y = 0; y < mapHeight; y++) {
            collisionGrid[y].resize(mapWidth, false);
        }

        std::cout << "Warning: Could not load collision file, using empty map" << std::endl;
    }

    initialized = true;
    PrintDebugInfo();
    return true;
}

void CollisionMap::Shutdown() {
    collisionGrid.clear();
    mapWidth = 0;
    mapHeight = 0;
    initialized = false;
}

bool CollisionMap::LoadFromCSV(const TCHAR* filename) {
    // Конвертируем TCHAR в char для работы с ifstream
    char charFilename[256];

#ifdef UNICODE
    WideCharToMultiByte(CP_ACP, 0, filename, -1, charFilename, sizeof(charFilename), NULL, NULL);
#else
    strcpy_s(charFilename, sizeof(charFilename), filename);
#endif

    std::ifstream file(charFilename);
    if (!file.is_open()) {
        std::cout << "Error: Cannot open collision file: " << charFilename << std::endl;
        return false;
    }

    std::vector<std::vector<std::string>> rawData;
    std::string line;

    // Читаем CSV файл
    while (std::getline(file, line)) {
        std::vector<std::string> row;
        std::stringstream ss(line);
        std::string cell;

        while (std::getline(ss, cell, ',')) {
            // Убираем пробелы
            cell.erase(std::remove(cell.begin(), cell.end(), ' '), cell.end());
            cell.erase(std::remove(cell.begin(), cell.end(), '\r'), cell.end());
            row.push_back(cell);
        }
        rawData.push_back(row);
    }
    file.close();

    if (rawData.empty()) {
        std::cout << "Error: Empty CSV file" << std::endl;
        return false;
    }

    // Пропускаем первую строку и первый столбец (координаты из Excel)
    mapHeight = rawData.size() - 1; // -1 для заголовка
    mapWidth = 0;

    // Определяем ширину
    for (size_t i = 1; i < rawData.size(); i++) {
        if (rawData[i].size() > 1) { // -1 для первого столбца с координатами
            mapWidth = (std::max)(mapWidth, (int)(rawData[i].size() - 1));
        }
    }

    if (mapWidth <= 0 || mapHeight <= 0) {
        std::cout << "Error: Invalid map dimensions: " << mapWidth << "x" << mapHeight << std::endl;
        return false;
    }

    // Создаем сетку коллизий
    collisionGrid.resize(mapHeight);
    for (int y = 0; y < mapHeight; y++) {
        collisionGrid[y].resize(mapWidth, false);
    }

    // Заполняем данные коллизий
    for (int y = 0; y < mapHeight; y++) {
        int sourceRow = y + 1; // +1 для пропуска заголовка
        if (sourceRow >= rawData.size()) break;

        for (int x = 0; x < mapWidth; x++) {
            int sourceCol = x + 1; // +1 для пропуска первого столбца
            if (sourceCol >= rawData[sourceRow].size()) {
                collisionGrid[y][x] = false; // Пустая ячейка = нет коллизии
            }
            else {
                const std::string& cellValue = rawData[sourceRow][sourceCol];
                // "k" или "K" означает коллизию
                collisionGrid[y][x] = (cellValue == "k" || cellValue == "K");
            }
        }
    }

    std::cout << "Successfully loaded collision map: " << mapWidth << "x" << mapHeight << std::endl;

    // Отладка: показываем первые 10x10 тайлов коллизий
    std::cout << "First 10x10 collision tiles:" << std::endl;
    for (int y = 0; y < std::min(10, mapHeight); y++) {
        for (int x = 0; x < std::min(10, mapWidth); x++) {
            std::cout << (collisionGrid[y][x] ? "█" : "·");
        }
        std::cout << std::endl;
    }

    return true;
}

bool CollisionMap::IsCollision(int tileX, int tileY) {
    if (!initialized) return true;

    // Проверка границ карты
    if (tileX < 0 || tileX >= mapWidth || tileY < 0 || tileY >= mapHeight) {
        return true; // За границами = коллизия
    }

    return collisionGrid[tileY][tileX];
}

bool CollisionMap::IsCollision(Vector2 worldPos) {
    Vector2 tilePos = WorldToTile(worldPos);
    return IsCollision((int)tilePos.x, (int)tilePos.y);
}

bool CollisionMap::IsCollisionRect(Vector2 worldPos, Vector2 size) {
    if (!initialized) return true;

    // Проверяем углы прямоугольника
    Vector2 corners[4] = {
        worldPos,                                      // Левый верхний
        Vector2(worldPos.x + size.x, worldPos.y),     // Правый верхний  
        Vector2(worldPos.x, worldPos.y + size.y),     // Левый нижний
        Vector2(worldPos.x + size.x, worldPos.y + size.y) // Правый нижний
    };

    for (int i = 0; i < 4; i++) {
        if (IsCollision(corners[i])) {
            return true;
        }
    }

    // Проверяем центр
    Vector2 center = worldPos + size * 0.5f;
    return IsCollision(center);
}

bool CollisionMap::LineOfSight(Vector2 from, Vector2 to) {
    if (!initialized) return true;

    Vector2 direction = (to - from).Normalize();
    float distance = (to - from).Length();
    float step = TILE_SIZE * 0.5f; // Половина тайла

    for (float d = 0; d < distance; d += step) {
        Vector2 checkPos = from + direction * d;
        if (IsCollision(checkPos)) {
            return false; // Путь заблокирован
        }
    }

    return true; // Линия видимости свободна
}

Vector2 CollisionMap::GetSafePosition(Vector2 desiredPos, Vector2 objectSize) {
    if (!initialized) {
        return Vector2(600, 600); // Центр карты по умолчанию
    }

    // Если позиция уже безопасна
    if (!IsCollisionRect(desiredPos, objectSize)) {
        return desiredPos;
    }

    // Поиск ближайшей безопасной позиции
    Vector2 tilePos = WorldToTile(desiredPos);
    const int maxRadius = 10;

    for (int radius = 1; radius <= maxRadius; radius++) {
        for (int dx = -radius; dx <= radius; dx++) {
            for (int dy = -radius; dy <= radius; dy++) {
                if (abs(dx) == radius || abs(dy) == radius) { // Только периметр
                    Vector2 testTilePos = Vector2(tilePos.x + dx, tilePos.y + dy);
                    Vector2 testWorldPos = TileToWorld((int)testTilePos.x, (int)testTilePos.y);

                    if (!IsCollisionRect(testWorldPos, objectSize)) {
                        return testWorldPos;
                    }
                }
            }
        }
    }

    // Fallback - центр карты
    return Vector2(GetMapPixelWidth() * 0.5f, GetMapPixelHeight() * 0.5f);
}

Vector2 CollisionMap::WorldToTile(Vector2 worldPos) {
    return Vector2(worldPos.x / TILE_SIZE, worldPos.y / TILE_SIZE);
}

Vector2 CollisionMap::TileToWorld(int tileX, int tileY) {
    return Vector2(tileX * TILE_SIZE, tileY * TILE_SIZE);
}

void CollisionMap::PrintDebugInfo() {
    if (!initialized) {
        std::cout << "CollisionMap: Not initialized" << std::endl;
        return;
    }

    int collisionCount = 0;
    for (const auto& row : collisionGrid) {
        for (bool collision : row) {
            if (collision) collisionCount++;
        }
    }

    std::cout << "=== CollisionMap Debug Info ===" << std::endl;
    std::cout << "Map size: " << mapWidth << "x" << mapHeight << " tiles" << std::endl;
    std::cout << "Pixel size: " << GetMapPixelWidth() << "x" << GetMapPixelHeight() << " pixels" << std::endl;
    std::cout << "Tile size: " << TILE_SIZE << "x" << TILE_SIZE << " pixels" << std::endl;
    std::cout << "Total collision tiles: " << collisionCount << std::endl;
    std::cout << "===============================" << std::endl;
}