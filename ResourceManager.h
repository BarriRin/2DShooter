#pragma once
#include "DxLib.h"
#include "GameState.h"
#include <unordered_map>
#include <string>

enum class SpriteType {
    // Player sprites
    PLAYER_IDLE,
    PLAYER_WALK,
    // Enemy sprites
    ENEMY_BASIC_IDLE,
    ENEMY_BASIC_WALK,
    ENEMY_BASIC_DEATH,
    ENEMY_FAST_IDLE,
    ENEMY_FAST_WALK,
    ENEMY_FAST_DEATH,
    ENEMY_TANK_IDLE,
    ENEMY_TANK_WALK,
    ENEMY_TANK_DAMAGE,
    ENEMY_TANK_DEATH,
    ENEMY_ELITE_IDLE,
    ENEMY_ELITE_WALK,
    ENEMY_ELITE_ATTACK,
    ENEMY_ELITE_DEATH,
    // Effects
    BULLET_TRAIL,
    EXPLOSION_SMALL,
    EXPLOSION_LARGE,
    SPARK_EFFECT,
    // Environment
    TREE_SHADOW,
    ROCK_SHADOW
};

struct SpriteInfo {
    int handle;
    int frameCount;
    int frameWidth;
    int frameHeight;
    int* frames;  // Array of frame handles for animations
    bool isAnimation;

    SpriteInfo() : handle(-1), frameCount(1), frameWidth(16), frameHeight(16),
        frames(nullptr), isAnimation(false) {}
    ~SpriteInfo() {
        if (frames) delete[] frames;
    }
};

class ResourceManager {
private:
    static ResourceManager* instance;
    std::unordered_map<SpriteType, SpriteInfo*> sprites;
    bool initialized;

    // Private constructor for singleton
    ResourceManager();

public:
    ~ResourceManager();

    // Singleton access
    static ResourceManager* GetInstance();
    static void DestroyInstance();

    // Initialization
    bool Initialize();
    void Shutdown();

    // Sprite loading
    bool LoadSprite(SpriteType type, const TCHAR* filename,
        int frameWidth = 16, int frameHeight = 16,
        int frameCount = 1, int framesPerRow = 1);

    // Sprite access
    int GetSpriteHandle(SpriteType type) const;
    int GetAnimationFrame(SpriteType type, int frameIndex) const;
    SpriteInfo* GetSpriteInfo(SpriteType type) const;

    // Drawing helpers - старые методы (для совместимости)
    void DrawSprite(SpriteType type, Vector2 position, float scale = 4.0f,
        int frameIndex = 0, float angle = 0.0f) const;
    void DrawSprite3D(SpriteType type, Vector3 position, float scale = 4.0f,
        int frameIndex = 0, float angle = 0.0f) const;

    // NEW: Camera-aware drawing methods (основные методы)
    void DrawSprite3DWithCamera(SpriteType type, Vector3 worldPosition,
        Vector2 cameraPos, float zoom, float scale = 4.0f,
        int frameIndex = 0, float angle = 0.0f) const;

private:
    // Helper methods
    void LoadAllSprites();
    bool LoadSingleSprite(SpriteType type, const TCHAR* filename);
    bool LoadAnimatedSprite(SpriteType type, const TCHAR* filename,
        int frameWidth, int frameHeight, int frameCount, int framesPerRow);

    // Camera coordinate conversion
    Vector2 WorldToScreen(Vector3 worldPos, Vector2 cameraPos, float zoom) const;
};