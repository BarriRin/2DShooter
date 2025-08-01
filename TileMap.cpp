#include "TileMap.h"
#include <algorithm>
#include <tchar.h>  // For _tcscmp

TileMap::TileMap() {
    // Initialize ground tiles with grass
    for (int x = 0; x < MAP_WIDTH; x++) {
        for (int y = 0; y < MAP_HEIGHT; y++) {
            groundTiles[x][y].type = GroundType::GRASS_1;
            groundTiles[x][y].position = TileToWorld(x, y);
        }
    }
}

TileMap::~TileMap() {
    // Cleanup sprites
    for (int handle : groundSprites) {
        if (handle != -1) DeleteGraph(handle);
    }
    for (int handle : objectSprites) {
        if (handle != -1) DeleteGraph(handle);
    }
}

bool TileMap::Initialize() {
    LoadGroundSprites();
    LoadObjectSprites();
    CreateTestMap();
    SetupObjectCollisions();
    return true;
}

void TileMap::LoadGroundSprites() {
    // Load ground tiles (64x64)
    std::vector<const TCHAR*> groundFiles = {
        TEXT("assets/tiles/grass_1.png"),
        TEXT("assets/tiles/grass_2.png"),
        TEXT("assets/tiles/grass_3.png"),
        TEXT("assets/tiles/grass_4.png"),
        TEXT("assets/tiles/flowers_1.png"),
        TEXT("assets/tiles/flowers_2.png"),
        TEXT("assets/tiles/flowers_3.png"),
        TEXT("assets/tiles/flowers_4.png"),
        TEXT("assets/tiles/bricks_full_1.png"),
        TEXT("assets/tiles/bricks_full_2.png"),
        TEXT("assets/tiles/bricks_cracked_1.png"),
        TEXT("assets/tiles/bricks_cracked_2.png"),
        TEXT("assets/tiles/bricks_right_1.png"),
        TEXT("assets/tiles/bricks_right_2.png"),
        TEXT("assets/tiles/bricks_up_1.png"),
        TEXT("assets/tiles/bricks_up_2.png")
    };

    groundSprites.resize(groundFiles.size());
    for (size_t i = 0; i < groundFiles.size(); i++) {
        groundSprites[i] = LoadGraph(groundFiles[i]);
        if (groundSprites[i] == -1) {
            // Fallback: create colored rectangle
            groundSprites[i] = MakeScreen(64, 64, TRUE);
            SetDrawScreen(groundSprites[i]);
            ClearDrawScreen();
            DrawBox(0, 0, 64, 64, GetColor(100 + i * 10, 150, 100), TRUE);
            SetDrawScreen(DX_SCREEN_BACK);
        }
    }
}

void TileMap::LoadObjectSprites() {
    // Load object sprites (various sizes)
    std::vector<const TCHAR*> objectFiles = {
        TEXT(""), // NONE - empty
        TEXT("assets/objects/tree_big.png"),
        TEXT("assets/objects/tree_medium.png"),
        TEXT("assets/objects/tree_small.png"),
        TEXT("assets/objects/bush_big.png"),
        TEXT("assets/objects/bush_medium.png"),
        TEXT("assets/objects/bush_small.png"),
        TEXT("assets/objects/wall_1.png"),
        TEXT("assets/objects/wall_2.png"),
        TEXT("assets/objects/wall_big.png"),
        TEXT("assets/objects/tower_big.png"),
        TEXT("assets/objects/tower_small.png"),
        TEXT("assets/objects/stairs_down.png"),
        TEXT("assets/objects/stairs_left.png"),
        TEXT("assets/objects/stairs_right.png"),
        TEXT("assets/objects/stairs_up.png"),
        TEXT("assets/objects/statue.png"),
        TEXT("assets/objects/column.png"),
        TEXT("assets/objects/cross.png"),
        TEXT("assets/objects/stone_big.png"),
        TEXT("assets/objects/stone_medium.png"),
        TEXT("assets/objects/stone_small.png"),
        TEXT("assets/objects/wooden_box.png"),
        TEXT("assets/objects/wooden_box_small.png"),
        TEXT("assets/objects/jug_1.png"),
        TEXT("assets/objects/jug_2.png"),
        TEXT("assets/objects/bench_right.png"),
        TEXT("assets/objects/bench_up.png"),
        TEXT("assets/objects/chest.png"),
        TEXT("assets/objects/barrel.png"),
        TEXT("assets/objects/grave_right.png"),
        TEXT("assets/objects/grave_up.png"),
        TEXT("assets/objects/pointer.png"),
        TEXT("assets/objects/rip.png"),
        TEXT("assets/objects/side_1.png"),
        TEXT("assets/objects/side_2.png")
    };

    objectSprites.resize(objectFiles.size());
    for (size_t i = 0; i < objectFiles.size(); i++) {
        if (i == 0 || _tcscmp(objectFiles[i], TEXT("")) == 0) {
            objectSprites[i] = -1; // No sprite for NONE
            continue;
        }

        objectSprites[i] = LoadGraph(objectFiles[i]);
        if (objectSprites[i] == -1) {
            // Fallback: create colored rectangle
            objectSprites[i] = MakeScreen(32, 32, TRUE);
            SetDrawScreen(objectSprites[i]);
            ClearDrawScreen();
            DrawBox(0, 0, 32, 32, GetColor(200, 100 + i * 5, 100), TRUE);
            SetDrawScreen(DX_SCREEN_BACK);
        }
    }
}

void TileMap::CreateTestMap() {
    // Create a test map with variety

    // Add some brick areas
    for (int x = 5; x < 10; x++) {
        for (int y = 3; y < 8; y++) {
            if ((x + y) % 2 == 0) {
                groundTiles[x][y].type = GroundType::BRICKS_FULL_1;
            }
            else {
                groundTiles[x][y].type = GroundType::BRICKS_CRACKED_1;
            }
        }
    }

    // Add flower patches
    for (int x = 12; x < 17; x++) {
        for (int y = 8; y < 12; y++) {
            GroundType flowerType = static_cast<GroundType>(
                static_cast<int>(GroundType::FLOWERS_1) + ((x + y) % 4));
            groundTiles[x][y].type = flowerType;
        }
    }

    // Add objects
    objects.clear();

    // Trees around the edges
    objects.push_back({ ObjectType::TREE_BIG, Vector2(100, 100), Vector2(64, 96), true, true, -1 });
    objects.push_back({ ObjectType::TREE_MEDIUM, Vector2(300, 150), Vector2(48, 72), true, true, -1 });
    objects.push_back({ ObjectType::TREE_SMALL, Vector2(500, 200), Vector2(32, 48), true, true, -1 });

    // Walls and structures
    objects.push_back({ ObjectType::WALL_BIG, Vector2(400, 300), Vector2(64, 64), true, true, -1 });
    objects.push_back({ ObjectType::TOWER_BIG, Vector2(600, 400), Vector2(64, 96), true, true, -1 });

    // Decorative items (no collision)
    objects.push_back({ ObjectType::CROSS, Vector2(200, 300), Vector2(16, 24), false, false, -1 });
    objects.push_back({ ObjectType::WOODEN_BOX_SMALL, Vector2(350, 250), Vector2(24, 24), false, false, -1 });
    objects.push_back({ ObjectType::JUG_1, Vector2(450, 180), Vector2(16, 20), false, false, -1 });

    // Rocks with collision
    objects.push_back({ ObjectType::STONE_BIG, Vector2(700, 200), Vector2(48, 32), true, true, -1 });
    objects.push_back({ ObjectType::STONE_MEDIUM, Vector2(150, 450), Vector2(32, 24), true, false, -1 }); // Blocks walking but not bullets
}

void TileMap::SetupObjectCollisions() {
    for (auto& obj : objects) {
        obj.hasCollision = IsObjectBlocking(obj.type);
        obj.size = GetObjectSize(obj.type);

        // Load sprite handle
        int spriteIndex = static_cast<int>(obj.type);
        if (spriteIndex > 0 && spriteIndex < objectSprites.size()) {
            obj.spriteHandle = objectSprites[spriteIndex];
        }
    }
}

bool TileMap::IsObjectBlocking(ObjectType type) {
    switch (type) {
        // Blocking objects
    case ObjectType::TREE_BIG:
    case ObjectType::TREE_MEDIUM:
    case ObjectType::TREE_SMALL:
    case ObjectType::WALL_1:
    case ObjectType::WALL_2:
    case ObjectType::WALL_BIG:
    case ObjectType::TOWER_BIG:
    case ObjectType::TOWER_SMALL:
    case ObjectType::STONE_BIG:
    case ObjectType::STATUE:
    case ObjectType::COLUMN:
        return true;

        // Non-blocking decorative objects
    case ObjectType::CROSS:
    case ObjectType::WOODEN_BOX_SMALL:
    case ObjectType::JUG_1:
    case ObjectType::JUG_2:
    case ObjectType::BUSH_SMALL:
    case ObjectType::STONE_SMALL:
        return false;

    default:
        return false;
    }
}

Vector2 TileMap::GetObjectSize(ObjectType type) {
    switch (type) {
    case ObjectType::TREE_BIG:      return Vector2(64, 96);
    case ObjectType::TREE_MEDIUM:   return Vector2(48, 72);
    case ObjectType::TREE_SMALL:    return Vector2(32, 48);
    case ObjectType::BUSH_BIG:      return Vector2(48, 32);
    case ObjectType::WALL_BIG:      return Vector2(64, 64);
    case ObjectType::TOWER_BIG:     return Vector2(64, 96);
    case ObjectType::STONE_BIG:     return Vector2(48, 32);
    case ObjectType::STATUE:        return Vector2(32, 48);
    default:                        return Vector2(32, 32);
    }
}

void TileMap::Draw() {
    DrawGroundLayer();
    // Objects will be drawn between characters and top layer
}

void TileMap::DrawGroundLayer() {
    // Draw all ground tiles
    for (int x = 0; x < MAP_WIDTH; x++) {
        for (int y = 0; y < MAP_HEIGHT; y++) {
            GroundTile& tile = groundTiles[x][y];
            int spriteIndex = static_cast<int>(tile.type);

            if (spriteIndex >= 0 && spriteIndex < groundSprites.size() && groundSprites[spriteIndex] != -1) {
                DrawGraph((int)tile.position.x, (int)tile.position.y, groundSprites[spriteIndex], TRUE);
            }
        }
    }
}

void TileMap::DrawObjectLayer() {
    // Draw all objects (sorted by Y for proper layering)
    std::vector<GameObject*> sortedObjects;
    for (auto& obj : objects) {
        sortedObjects.push_back(&obj);
    }

    std::sort(sortedObjects.begin(), sortedObjects.end(),
        [](const GameObject* a, const GameObject* b) {
            return a->position.y < b->position.y;
        });

    for (auto* obj : sortedObjects) {
        if (obj->spriteHandle != -1) {
            DrawGraph((int)obj->position.x, (int)obj->position.y, obj->spriteHandle, TRUE);
        }
    }
}

bool TileMap::CanWalkTo(Vector2 worldPos) {
    // Check object collisions
    for (const auto& obj : objects) {
        if (!obj.hasCollision) continue;

        // Simple AABB collision
        if (worldPos.x >= obj.position.x &&
            worldPos.x <= obj.position.x + obj.size.x &&
            worldPos.y >= obj.position.y &&
            worldPos.y <= obj.position.y + obj.size.y) {
            return false;
        }
    }

    // Check map bounds
    if (worldPos.x < 0 || worldPos.x >= MAP_WIDTH * TILE_SIZE ||
        worldPos.y < 0 || worldPos.y >= MAP_HEIGHT * TILE_SIZE) {
        return false;
    }

    return true;
}

bool TileMap::LineOfSight(Vector2 from, Vector2 to) {
    // Simple line-of-sight check for bullets
    Vector2 direction = (to - from).Normalize();
    float distance = (to - from).Length();
    float step = 8.0f; // Check every 8 pixels

    for (float d = 0; d < distance; d += step) {
        Vector2 checkPos = from + direction * d;

        // Check if any blocking object is in the way
        for (const auto& obj : objects) {
            if (!obj.blocksProjectiles) continue;

            if (checkPos.x >= obj.position.x &&
                checkPos.x <= obj.position.x + obj.size.x &&
                checkPos.y >= obj.position.y &&
                checkPos.y <= obj.position.y + obj.size.y) {
                return false;
            }
        }
    }

    return true;
}

Vector2 TileMap::WorldToTile(Vector2 worldPos) {
    return Vector2(worldPos.x / TILE_SIZE, worldPos.y / TILE_SIZE);
}

Vector2 TileMap::TileToWorld(int tileX, int tileY) {
    return Vector2(tileX * TILE_SIZE, tileY * TILE_SIZE);
}

GameObject* TileMap::GetObjectAt(Vector2 worldPos) {
    for (auto& obj : objects) {
        if (worldPos.x >= obj.position.x &&
            worldPos.x <= obj.position.x + obj.size.x &&
            worldPos.y >= obj.position.y &&
            worldPos.y <= obj.position.y + obj.size.y) {
            return &obj;
        }
    }
    return nullptr;
}