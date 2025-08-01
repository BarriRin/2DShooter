#pragma once
#include "DxLib.h"
#include "GameState.h"
#include "ResourceManager.h"
#include "Player.h"
#include "Enemy.h"
#include "Bullet.h"
#include "Menu.h"
#include "Camera.h"           // Система камеры с dead zone
#include <vector>
#include <memory>

// Forward declarations
class BackgroundMap;

class Game {
private:
    GameState currentState;

    // Игровые объекты
    std::unique_ptr<Player> player;
    std::vector<std::unique_ptr<Bullet>> bullets;
    std::vector<std::unique_ptr<Enemy>> enemies;
    std::unique_ptr<Menu> menu;

    // Новые системы
    std::unique_ptr<Camera> camera;              // 2D камера с dead zone
    std::unique_ptr<BackgroundMap> backgroundMap; // PNG карта

    // Игровые переменные
    int score;
    int wave;
    int enemiesKilled;
    bool gameOver;
    DWORD lastShootTime;
    DWORD lastEnemySpawn;

    // 2.5D Camera (для 3D рендеринга спрайтов)
    Vector3 cameraPos;
    Vector3 cameraTarget;
    float cameraAngle;

public:
    Game();
    ~Game();

    bool Initialize();
    void Run();
    void Shutdown();

private:
    void Update();
    void Draw();

    // Обновление состояний
    void UpdateGame();
    void UpdateMenu();

    // Отрисовка
    void DrawGame();
    void DrawMenu();

    // Игровая логика
    void SpawnEnemy();
    void RestartGame();

    // 2.5D специфичные функции
    void Setup3DCamera();
};