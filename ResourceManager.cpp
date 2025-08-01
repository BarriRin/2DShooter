#define NOMINMAX
#include "ResourceManager.h"
#include <math.h>

ResourceManager* ResourceManager::instance = nullptr;

ResourceManager::ResourceManager() : initialized(false) {
}

ResourceManager::~ResourceManager() {
    Shutdown();
}

ResourceManager* ResourceManager::GetInstance() {
    if (!instance) {
        instance = new ResourceManager();
    }
    return instance;
}

void ResourceManager::DestroyInstance() {
    if (instance) {
        delete instance;
        instance = nullptr;
    }
}

bool ResourceManager::Initialize() {
    if (initialized) return true;

    LoadAllSprites();
    initialized = true;
    return true;
}

void ResourceManager::Shutdown() {
    for (auto& pair : sprites) {
        if (pair.second) {
            if (pair.second->handle != -1) {
                DeleteGraph(pair.second->handle);
            }
            delete pair.second;
        }
    }
    sprites.clear();
    initialized = false;
}

void ResourceManager::LoadAllSprites() {
    // Load ninja player sprites (16x16 sprites, scaling to 64x64)
    LoadAnimatedSprite(SpriteType::PLAYER_IDLE, TEXT("assets/sprites/player_idle.png"), 16, 16, 4, 4); // 4 frames horizontal
    LoadAnimatedSprite(SpriteType::PLAYER_WALK, TEXT("assets/sprites/player_walk.png"), 16, 16, 16, 4); // 4x4 grid = 16 frames

    // Load enemy sprites
    // Basic enemy (blue skulls)
    LoadAnimatedSprite(SpriteType::ENEMY_BASIC_IDLE, TEXT("assets/sprites/enemy_basic_idle.png"), 16, 16, 4, 4);
    LoadAnimatedSprite(SpriteType::ENEMY_BASIC_WALK, TEXT("assets/sprites/enemy_basic_walk.png"), 16, 16, 16, 4);
    LoadSprite(SpriteType::ENEMY_BASIC_DEATH, TEXT("assets/sprites/enemy_basic_death.png")); // Single frame

    // Fast enemy (red hearts)
    LoadAnimatedSprite(SpriteType::ENEMY_FAST_IDLE, TEXT("assets/sprites/enemy_fast_idle.png"), 16, 16, 4, 4);
    LoadAnimatedSprite(SpriteType::ENEMY_FAST_WALK, TEXT("assets/sprites/enemy_fast_walk.png"), 16, 16, 16, 4);
    LoadSprite(SpriteType::ENEMY_FAST_DEATH, TEXT("assets/sprites/enemy_fast_death.png")); // Single frame

    // Tank enemy (green slimes)
    LoadAnimatedSprite(SpriteType::ENEMY_TANK_IDLE, TEXT("assets/sprites/enemy_tank_idle.png"), 16, 16, 4, 4);
    LoadAnimatedSprite(SpriteType::ENEMY_TANK_WALK, TEXT("assets/sprites/enemy_tank_walk.png"), 16, 16, 16, 4);
    LoadAnimatedSprite(SpriteType::ENEMY_TANK_DAMAGE, TEXT("assets/sprites/enemy_tank_damage.png"), 16, 16, 4, 4);
    LoadSprite(SpriteType::ENEMY_TANK_DEATH, TEXT("assets/sprites/enemy_tank_death.png")); // Single frame

    // Elite enemy (green robot)
    LoadSprite(SpriteType::ENEMY_ELITE_IDLE, TEXT("assets/sprites/enemy_elite_idle.png"));
    LoadAnimatedSprite(SpriteType::ENEMY_ELITE_WALK, TEXT("assets/sprites/enemy_elite_walk.png"), 16, 16, 3, 3);
    LoadAnimatedSprite(SpriteType::ENEMY_ELITE_ATTACK, TEXT("assets/sprites/enemy_elite_attack.png"), 16, 16, 4, 4);
    LoadAnimatedSprite(SpriteType::ENEMY_ELITE_DEATH, TEXT("assets/sprites/enemy_elite_death.png"), 16, 16, 6, 6);

    // Load effect sprites
    LoadAnimatedSprite(SpriteType::BULLET_TRAIL, TEXT("assets/effects/bullet_trail.png"), 16, 16, 3, 3);
    LoadAnimatedSprite(SpriteType::EXPLOSION_SMALL, TEXT("assets/effects/explosion_small.png"), 16, 16, 4, 4);
    LoadAnimatedSprite(SpriteType::EXPLOSION_LARGE, TEXT("assets/effects/explosion_large.png"), 32, 32, 6, 6);
    LoadAnimatedSprite(SpriteType::SPARK_EFFECT, TEXT("assets/effects/sparks.png"), 16, 16, 3, 3);
}

bool ResourceManager::LoadSprite(SpriteType type, const TCHAR* filename,
    int frameWidth, int frameHeight,
    int frameCount, int framesPerRow) {
    if (frameCount <= 1) {
        return LoadSingleSprite(type, filename);
    }
    else {
        return LoadAnimatedSprite(type, filename, frameWidth, frameHeight, frameCount, framesPerRow);
    }
}

bool ResourceManager::LoadSingleSprite(SpriteType type, const TCHAR* filename) {
    int handle = LoadGraph(filename);
    if (handle == -1) {
        // Fallback: create a colored rectangle if file doesn't exist
        handle = MakeScreen(16, 16, TRUE);
        SetDrawScreen(handle);
        ClearDrawScreen();
        DrawBox(0, 0, 16, 16, GetColor(255, 0, 255), TRUE); // Magenta for missing sprites
        SetDrawScreen(DX_SCREEN_BACK);
    }

    SpriteInfo* info = new SpriteInfo();
    info->handle = handle;
    info->frameCount = 1;
    info->frameWidth = 16;
    info->frameHeight = 16;
    info->isAnimation = false;

    sprites[type] = info;
    return true;
}

bool ResourceManager::LoadAnimatedSprite(SpriteType type, const TCHAR* filename,
    int frameWidth, int frameHeight,
    int frameCount, int framesPerRow) {
    SpriteInfo* info = new SpriteInfo();
    info->frameCount = frameCount;
    info->frameWidth = frameWidth;
    info->frameHeight = frameHeight;
    info->frames = new int[frameCount];
    info->isAnimation = true;

    // Calculate frames per column
    int framesPerColumn = (frameCount + framesPerRow - 1) / framesPerRow;

    // Try to load using LoadDivGraph
    int result = LoadDivGraph(filename, frameCount, framesPerRow, framesPerColumn,
        frameWidth, frameHeight, info->frames);

    if (result == -1) {
        // Fallback: try to load as single image and create colored rectangles
        int masterHandle = LoadGraph(filename);
        if (masterHandle != -1) {
            DeleteGraph(masterHandle);
        }

        // Create fallback colored rectangles for each frame
        for (int i = 0; i < frameCount; i++) {
            info->frames[i] = MakeScreen(frameWidth, frameHeight, TRUE);
            if (info->frames[i] != -1) {
                SetDrawScreen(info->frames[i]);
                ClearDrawScreen();
                int color = GetColor(255, (i * 50) % 255, 255);
                DrawBox(0, 0, frameWidth, frameHeight, color, TRUE);
            }
        }
        SetDrawScreen(DX_SCREEN_BACK);
    }

    sprites[type] = info;
    return true;
}

int ResourceManager::GetSpriteHandle(SpriteType type) const {
    auto it = sprites.find(type);
    if (it != sprites.end() && it->second) {
        if (it->second->isAnimation && it->second->frames) {
            return it->second->frames[0]; // Return first frame
        }
        return it->second->handle;
    }
    return -1;
}

int ResourceManager::GetAnimationFrame(SpriteType type, int frameIndex) const {
    auto it = sprites.find(type);
    if (it != sprites.end() && it->second && it->second->isAnimation && it->second->frames) {
        frameIndex = frameIndex % it->second->frameCount; // Wrap around
        return it->second->frames[frameIndex];
    }
    return GetSpriteHandle(type); // Fallback to static sprite
}

SpriteInfo* ResourceManager::GetSpriteInfo(SpriteType type) const {
    auto it = sprites.find(type);
    return (it != sprites.end()) ? it->second : nullptr;
}

void ResourceManager::DrawSprite(SpriteType type, Vector2 position, float scale,
    int frameIndex, float angle) const {
    int handle = GetAnimationFrame(type, frameIndex);
    if (handle == -1) return;

    SpriteInfo* info = GetSpriteInfo(type);
    if (!info) return;

    int drawWidth = (int)(info->frameWidth * scale);
    int drawHeight = (int)(info->frameHeight * scale);

    if (angle != 0.0f) {
        // Draw with rotation
        DrawRotaGraph((int)position.x, (int)position.y, scale, angle, handle, TRUE);
    }
    else {
        // Draw without rotation (faster)
        DrawExtendGraph((int)(position.x - drawWidth / 2), (int)(position.y - drawHeight / 2),
            (int)(position.x + drawWidth / 2), (int)(position.y + drawHeight / 2),
            handle, TRUE);
    }
}

void ResourceManager::DrawSprite3D(SpriteType type, Vector3 position, float scale,
    int frameIndex, float angle) const {
    // For 2.5D effect, draw sprite as billboard using 2D functions with 3D positioning
    int handle = GetAnimationFrame(type, frameIndex);
    if (handle == -1) return;

    SpriteInfo* info = GetSpriteInfo(type);
    if (!info) return;

    // Convert 3D position to 2D screen coordinates for isometric view
    int screenX = (int)position.x;
    int screenY = (int)position.z;

    float drawWidth = info->frameWidth * scale;
    float drawHeight = info->frameHeight * scale;

    if (angle != 0.0f) {
        // Draw with rotation
        DrawRotaGraph(screenX, screenY, scale, angle, handle, TRUE);
    }
    else {
        // Draw without rotation (faster)
        DrawExtendGraph((int)(screenX - drawWidth / 2), (int)(screenY - drawHeight / 2),
            (int)(screenX + drawWidth / 2), (int)(screenY + drawHeight / 2),
            handle, TRUE);
    }
}

// NEW: Camera-aware drawing method - ОСНОВНОЙ МЕТОД
void ResourceManager::DrawSprite3DWithCamera(SpriteType type, Vector3 worldPosition,
    Vector2 cameraPos, float zoom, float scale, int frameIndex, float angle) const {

    // Пересчитываем мировые координаты в экранные с учетом камеры и зума
    Vector2 screenPos = WorldToScreen(worldPosition, cameraPos, zoom);

    // Получаем handle спрайта
    int handle = GetAnimationFrame(type, frameIndex);
    if (handle == -1) return;

    SpriteInfo* info = GetSpriteInfo(type);
    if (!info) return;

    // Вычисляем размер спрайта на экране с учетом зума
    float finalScale = scale * zoom;
    float drawWidth = info->frameWidth * finalScale;
    float drawHeight = info->frameHeight * finalScale;

    if (angle != 0.0f) {
        // Draw with rotation
        DrawRotaGraph((int)screenPos.x, (int)screenPos.y, finalScale, angle, handle, TRUE);
    }
    else {
        // Draw without rotation (faster)
        DrawExtendGraph((int)(screenPos.x - drawWidth / 2), (int)(screenPos.y - drawHeight / 2),
            (int)(screenPos.x + drawWidth / 2), (int)(screenPos.y + drawHeight / 2),
            handle, TRUE);
    }
}

Vector2 ResourceManager::WorldToScreen(Vector3 worldPos, Vector2 cameraPos, float zoom) const {
    // Размер видимой области в мировых координатах
    float viewWidth = SCREEN_WIDTH / zoom;   // 300 пикселей мира при зуме x4
    float viewHeight = SCREEN_HEIGHT / zoom; // 225 пикселей мира при зуме x4

    // Левый верхний угол видимой области (центрируем камеру)
    float viewStartX = cameraPos.x - viewWidth / 2;
    float viewStartY = cameraPos.y - viewHeight / 2;

    // Пересчитываем мировые координаты в экранные
    float screenX = (worldPos.x - viewStartX) * zoom;
    float screenY = (worldPos.z - viewStartY) * zoom; // z для 2.5D

    return Vector2(screenX, screenY);
}