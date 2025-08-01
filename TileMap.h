#pragma once
#include "DxLib.h"
#include "GameState.h"
#include "ResourceManager.h"
#include <vector>
#include <string>

// Ground tile types (64x64)
enum class GroundType {
    GRASS_1,
    GRASS_2,
    GRASS_3,
    GRASS_4,
    FLOWERS_1,
    FLOWERS_2,
    FLOWERS_3,
    FLOWERS_4,
    BRICKS_FULL_1,
    BRICKS_FULL_2,
    BRICKS_CRACKED_1,
    BRICKS_CRACKED_2,
    BRICKS_RIGHT_1,
    BRICKS_RIGHT_2,
    BRICKS_UP_1,
    BRICKS_UP_2
};

// Object types (various sizes)
enum class ObjectType {
    NONE,           // Empty space

    // Trees and nature
    TREE_BIG,
    TREE_MEDIUM,
    TREE_SMALL,
    BUSH_BIG,
    BUSH_MEDIUM,
    BUSH_SMALL,

    // Buildings
    WALL_1,
    WALL_2,
    WALL_BIG,
    TOWER_BIG,
    TOWER_SMALL,
    STAIRS_DOWN,
    STAIRS_LEFT,
    STAIRS_RIGHT,
    STAIRS_UP,

    // Decorative objects
    STATUE,
    COLUMN,
    CROSS,
    STONE_BIG,
    STONE_MEDIUM,
    STONE_SMALL,
    WOODEN_BOX,
    WOODEN_BOX_SMALL,
    JUG_1,
    JUG_2,

    // Interactive
    BENCH_RIGHT,
    BENCH_UP,
    CHEST,
    BARREL,
    GRAVE_RIGHT,
    GRAVE_UP,
    POINTER,
    RIP,
    SIDE_1,
    SIDE_2
};

struct GroundTile {
    GroundType type;
    Vector2 position;
    int height;          // Высота: 0=низина, 1=обычный, 2=возвышенность  
    bool hasStairs;      // Есть ли лестница для перехода по высоте
};

struct GameObject {
    ObjectType type;
    Vector2 position;
    Vector2 size;        // Actual size in pixels
    bool hasCollision;   // Blocks movement
    bool blocksProjectiles; // Blocks bullets
    int spriteHandle;
};

class TileMap {
private:
    static const int MAP_WIDTH = 80;   // Увеличено с 20
    static const int MAP_HEIGHT = 60;  // Увеличено с 15
    static const int TILE_SIZE = 64;

    GroundTile groundTiles[MAP_WIDTH][MAP_HEIGHT];
    std::vector<GameObject> objects;

    // Sprite handles
    std::vector<int> groundSprites;
    std::vector<int> objectSprites;

public:
    TileMap();
    ~TileMap();

    bool Initialize();
    void LoadGroundSprites();
    void LoadObjectSprites();
    void CreateTestMap();

    void Draw();
    void DrawGroundLayer();
    void DrawObjectLayer();

    // Collision detection
    bool CanWalkTo(Vector2 worldPos);
    bool LineOfSight(Vector2 from, Vector2 to); // For bullets

    // Utility
    Vector2 WorldToTile(Vector2 worldPos);
    Vector2 TileToWorld(int tileX, int tileY);
    GameObject* GetObjectAt(Vector2 worldPos);

private:
    void SetupObjectCollisions();
    bool IsObjectBlocking(ObjectType type);
    Vector2 GetObjectSize(ObjectType type);
};