#define NOMINMAX  // Отключаем макросы min/max из Windows
#include "Game.h"
#include "CollisionMap.h"
#include "BackgroundMap.h"
#include <algorithm>
#include <math.h>

Game::Game()
    : currentState(GameState::MENU)
    , score(0)
    , wave(1)
    , enemiesKilled(0)
    , gameOver(false)
    , lastShootTime(0)
    , lastEnemySpawn(0)
    , cameraAngle(0.0f) {

    // Initialize camera for 2.5D view
    cameraPos = Vector3(600, CAMERA_HEIGHT, 300); // Центр карты 1200x1200
    cameraTarget = Vector3(600, 0, 600);
}

Game::~Game() {
}

bool Game::Initialize() {
    // Initialize DxLib
    ChangeWindowMode(TRUE);
    SetMainWindowText(TEXT("2.5D Shooter Game"));
    SetGraphMode(SCREEN_WIDTH, SCREEN_HEIGHT, 32);

    if (DxLib_Init() == -1) {
        return false;
    }

    SetDrawScreen(DX_SCREEN_BACK);

    // Hide mouse cursor and use custom crosshair
    SetMouseDispFlag(FALSE);

    // Initialize Resource Manager FIRST
    ResourceManager* resourceManager = ResourceManager::GetInstance();
    if (!resourceManager->Initialize()) {
        return false;
    }

    // Initialize collision system
    if (!CollisionMap::Initialize(TEXT("assets/collision.csv"))) {
        return false;
    }

    // Initialize 3D settings for 2.5D
    Setup3DCamera();

    // Create game objects
    player = std::make_unique<Player>(Vector2(600, 600)); // Центр карты
    menu = std::make_unique<Menu>();
    camera = std::make_unique<Camera>();
    backgroundMap = std::make_unique<BackgroundMap>();

    if (!menu->Initialize()) {
        return false;
    }

    if (!backgroundMap->Initialize(TEXT("assets/map_background.png"))) {
        return false;
    }

    // Initialize camera
    Vector2 mapBounds = Vector2(1200, 1200); // Размер карты
    camera->Initialize(player->GetPosition(), mapBounds);
    camera->SetDeadZone(50, 50); // Уменьшенный dead zone для зума
    camera->SetFollowSpeed(0.08f); // Плавность камеры

    return true;
}

void Game::Setup3DCamera() {
    // Enable 3D mode
    SetUseZBuffer3D(TRUE);
    SetWriteZBuffer3D(TRUE);
    SetUseBackCulling(TRUE);

    // Get player position for camera following
    Vector2 playerPos = player ? player->GetPosition() : Vector2(600, 600);

    // 2.5D Isometric camera setup - ПРИБЛИЖЕННАЯ КАМЕРА
    float cameraDistance = 250.0f;  // Уменьшено для приближения
    float cameraHeight = 200.0f;    // Ниже для лучшего обзора

    // Position camera above and behind player for 2.5D effect
    cameraPos.x = playerPos.x;
    cameraPos.y = cameraHeight;
    cameraPos.z = playerPos.y - cameraDistance;

    // Camera looks at player position
    cameraTarget.x = playerPos.x;
    cameraTarget.y = 0.0f;
    cameraTarget.z = playerPos.y;

    // Set camera with 2.5D positioning
    SetCameraPositionAndTarget_UpVecY(
        VGet(cameraPos.x, cameraPos.y, cameraPos.z),
        VGet(cameraTarget.x, cameraTarget.y, cameraTarget.z)
    );

    // Set perspective projection for 2.5D feel
    SetupCamera_Perspective(45.0f * DX_PI_F / 180.0f);

    // Set lighting for better visibility
    SetLightPosition(VGet(playerPos.x, 400.0f, playerPos.y - 200.0f));
    SetLightDirection(VGet(0.2f, -0.8f, 0.5f));
}

void Game::Run() {
    while (ProcessMessage() == 0 && !CheckHitKey(KEY_INPUT_ESCAPE)) {
        Update();
        Draw();
    }
}

void Game::Update() {
    switch (currentState) {
    case GameState::MENU:
        UpdateMenu();
        break;
    case GameState::PLAYING:
        UpdateGame();
        break;
    case GameState::GAME_OVER:
        if (CheckHitKey(KEY_INPUT_R)) {
            RestartGame();
        }
        if (CheckHitKey(KEY_INPUT_M)) {
            currentState = GameState::MENU;
        }
        break;
    }
}

void Game::UpdateMenu() {
    MenuOption selected = menu->Update();

    if (CheckHitKey(KEY_INPUT_RETURN)) {
        switch (selected) {
        case MenuOption::START_GAME:
            currentState = GameState::PLAYING;
            RestartGame();
            break;
        case MenuOption::OPTIONS:
            // TODO: Implement options menu
            break;
        case MenuOption::EXIT:
            DxLib_End();
            exit(0);
            break;
        }
    }
}

void Game::UpdateGame() {
    if (gameOver) return;

    // Update player
    player->Update();

    // Update camera to follow player with dead zone
    camera->Update(player->GetPosition());

    // Update 3D camera for 2.5D rendering
    Setup3DCamera();

    // Handle shooting with camera offset for mouse position
    if ((GetMouseInput() & MOUSE_INPUT_LEFT) && GetNowCount() - lastShootTime > 150) {
        // Получаем позицию мыши в мировых координатах
        int mouseX, mouseY;
        GetMousePoint(&mouseX, &mouseY);
        Vector2 worldMousePos = camera->ScreenToWorld(Vector2(mouseX, mouseY));

        // Вычисляем угол к мировой позиции мыши
        Vector2 direction = worldMousePos - player->GetPosition();
        float shootAngle = atan2(direction.y, direction.x);

        bullets.push_back(std::make_unique<Bullet>(player->GetPosition(), shootAngle));
        lastShootTime = GetNowCount();
    }

    // Update bullets
    for (auto& bullet : bullets) {
        bullet->Update();
    }

    // Update enemies
    for (auto& enemy : enemies) {
        enemy->Update(player->GetPosition());
    }

    // Spawn enemies - с учетом позиции камеры для спавна за экраном
    DWORD currentTime = GetNowCount();
    int spawnDelay = 3000 - (wave * 200); // Faster spawning each wave
    if (spawnDelay < 1000) spawnDelay = 1000; // Minimum 1 second

    if (currentTime - lastEnemySpawn > spawnDelay) {
        SpawnEnemy();
        lastEnemySpawn = currentTime;
    }

    // Check collisions - IMPROVED WITH LINE OF SIGHT
    for (auto& bullet : bullets) {
        if (!bullet->IsActive()) continue;

        // Check bullet-wall collisions
        if (CollisionMap::IsCollision(bullet->GetPosition())) {
            bullet->Deactivate();
            continue;
        }

        // Check bullet-enemy collisions
        for (auto& enemy : enemies) {
            if (!enemy->IsActive()) continue;

            if (enemy->CheckCollisionWithBullet(bullet->GetPosition(), bullet->GetSize())) {
                // Check if enemy will die from this damage
                bool willDie = (enemy->GetHealth() <= bullet->GetDamage());

                enemy->TakeDamage(bullet->GetDamage());
                bullet->Deactivate();

                // Count kill immediately when damage is dealt
                if (willDie) {
                    score += 10;
                    enemiesKilled++;
                }
                break;
            }
        }
    }

    // Check player-enemy collisions
    for (auto& enemy : enemies) {
        if (enemy->CheckCollisionWithPlayer(player->GetPosition())) {
            player->TakeDamage(10);
            enemy->Destroy();

            if (!player->IsAlive()) {
                gameOver = true;
                currentState = GameState::GAME_OVER;
            }
        }
    }

    // Remove inactive objects
    bullets.erase(std::remove_if(bullets.begin(), bullets.end(),
        [](const std::unique_ptr<Bullet>& b) { return !b->IsActive(); }), bullets.end());
    enemies.erase(std::remove_if(enemies.begin(), enemies.end(),
        [](const std::unique_ptr<Enemy>& e) { return !e->IsActive(); }), enemies.end());

    // Check for next wave
    if (enemiesKilled >= wave * 3) {
        wave++;
        enemiesKilled = 0;
    }

    // Debug: reload collisions on F5
    if (CheckHitKey(KEY_INPUT_F5)) {
        CollisionMap::Initialize(TEXT("assets/collision.csv"));
        backgroundMap->Initialize(TEXT("assets/map_background.png"));
    }
}

void Game::Draw() {
    switch (currentState) {
    case GameState::MENU:
        DrawMenu();
        break;
    case GameState::PLAYING:
    case GameState::GAME_OVER:
        DrawGame();
        break;
    }
}

void Game::DrawMenu() {
    menu->Draw();
}

void Game::DrawGame() {
    ClearDrawScreen();

    // Получаем позицию камеры
    Vector2 cameraPos = camera->GetPosition();
    const float ZOOM_LEVEL = 4.0f;

    // Draw background map with camera position  
    if (backgroundMap) {
        backgroundMap->Draw(cameraPos);
    }

    // Switch to 3D mode for game objects
    SetUseZBuffer3D(TRUE);

    // ПРАВИЛЬНАЯ ОТРИСОВКА ОБЪЕКТОВ С КАМЕРОЙ
    ResourceManager* rm = ResourceManager::GetInstance();
    if (rm) {
        // Рисуем объекты с учетом камеры через новый метод ResourceManager

        // Player
        SpriteType playerSprite = player->GetCurrentSpriteType();
        int playerFrame = player->GetDirectionalFrame();
        rm->DrawSprite3DWithCamera(playerSprite, player->GetPosition3D(),
            cameraPos, ZOOM_LEVEL, 4.0f, playerFrame, 0.0f);

        // Bullets
        for (const auto& bullet : bullets) {
            // Простой спрайт для пуль (пока что круг)
            Vector3 bulletPos3D = bullet->GetPosition3D();
            // Рисуем пулю как простой круг в экранных координатах
            Vector2 screenPos = rm->WorldToScreen(bulletPos3D, cameraPos, ZOOM_LEVEL);
            DrawCircle((int)screenPos.x, (int)screenPos.y, (int)(3 * ZOOM_LEVEL),
                GetColor(255, 255, 0), TRUE);
        }

        // Enemies
        for (const auto& enemy : enemies) {
            SpriteType enemySprite = enemy->GetCurrentSpriteType();
            int enemyFrame = enemy->GetDirectionalFrame();
            rm->DrawSprite3DWithCamera(enemySprite, enemy->GetPosition3D(),
                cameraPos, ZOOM_LEVEL, 4.0f, enemyFrame, 0.0f);
        }
    }

    // Switch to 2D mode for UI
    SetUseZBuffer3D(FALSE);

    // Draw crosshair at mouse position
    int mouseX, mouseY;
    GetMousePoint(&mouseX, &mouseY);
    int crosshairSize = 8;
    int crosshairColor = GetColor(255, 255, 0);

    // Draw crosshair
    DrawLine(mouseX - crosshairSize, mouseY, mouseX + crosshairSize, mouseY, crosshairColor);
    DrawLine(mouseX, mouseY - crosshairSize, mouseX, mouseY + crosshairSize, crosshairColor);
    DrawCircle(mouseX, mouseY, crosshairSize, crosshairColor, FALSE);

    // Draw UI (2D overlay)
    DrawFormatString(10, 10, GetColor(255, 255, 255), TEXT("Health: %d"), player->GetHealth());
    DrawFormatString(10, 30, GetColor(255, 255, 255), TEXT("Score: %d"), score);
    DrawFormatString(10, 50, GetColor(255, 255, 255), TEXT("Wave: %d"), wave);
    DrawFormatString(10, 70, GetColor(255, 255, 255), TEXT("Enemies: %d"), (int)enemies.size());

    // Debug info
    Vector2 playerPos = player->GetPosition();
    Vector2 cameraPos = camera->GetPosition();
    DrawFormatString(10, 100, GetColor(200, 200, 200), TEXT("Player: %.0f,%.0f"), playerPos.x, playerPos.y);
    DrawFormatString(10, 120, GetColor(200, 200, 200), TEXT("Camera: %.0f,%.0f"), cameraPos.x, cameraPos.y);

    // Draw controls
    DrawString(10, SCREEN_HEIGHT - 100, TEXT("WASD - Move"), GetColor(200, 200, 200));
    DrawString(10, SCREEN_HEIGHT - 80, TEXT("Mouse - Aim"), GetColor(200, 200, 200));
    DrawString(10, SCREEN_HEIGHT - 60, TEXT("Left Click - Shoot"), GetColor(200, 200, 200));
    DrawString(10, SCREEN_HEIGHT - 40, TEXT("F5 - Reload Map"), GetColor(200, 200, 200));
    DrawString(10, SCREEN_HEIGHT - 20, TEXT("ESC - Exit"), GetColor(200, 200, 200));

    if (currentState == GameState::GAME_OVER) {
        // Draw game over screen
        DrawBox(SCREEN_WIDTH / 2 - 150, SCREEN_HEIGHT / 2 - 50,
            SCREEN_WIDTH / 2 + 150, SCREEN_HEIGHT / 2 + 50,
            GetColor(0, 0, 0), TRUE);
        DrawBox(SCREEN_WIDTH / 2 - 150, SCREEN_HEIGHT / 2 - 50,
            SCREEN_WIDTH / 2 + 150, SCREEN_HEIGHT / 2 + 50,
            GetColor(255, 255, 255), FALSE);

        DrawString(SCREEN_WIDTH / 2 - 70, SCREEN_HEIGHT / 2 - 30, TEXT("GAME OVER!"), GetColor(255, 0, 0));
        DrawFormatString(SCREEN_WIDTH / 2 - 80, SCREEN_HEIGHT / 2 - 10, GetColor(255, 255, 255), TEXT("Final Score: %d"), score);
        DrawString(SCREEN_WIDTH / 2 - 70, SCREEN_HEIGHT / 2 + 10, TEXT("R - Restart"), GetColor(255, 255, 255));
        DrawString(SCREEN_WIDTH / 2 - 60, SCREEN_HEIGHT / 2 + 30, TEXT("M - Menu"), GetColor(255, 255, 255));
    }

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

    void Game::SpawnEnemy() {
        // Спаун врагов за пределами видимой области камеры
        Vector2 cameraPos = camera->GetPosition();
        Vector2 spawnPos;
        int side = GetRand(3);

        const int spawnMargin = 100; // Расстояние за экраном для спавна

        switch (side) {
        case 0: // Сверху
            spawnPos = Vector2(cameraPos.x + GetRand(SCREEN_WIDTH), cameraPos.y - spawnMargin);
            break;
        case 1: // Справа
            spawnPos = Vector2(cameraPos.x + SCREEN_WIDTH + spawnMargin, cameraPos.y + GetRand(SCREEN_HEIGHT));
            break;
        case 2: // Снизу
            spawnPos = Vector2(cameraPos.x + GetRand(SCREEN_WIDTH), cameraPos.y + SCREEN_HEIGHT + spawnMargin);
            break;
        case 3: // Слева
            spawnPos = Vector2(cameraPos.x - spawnMargin, cameraPos.y + GetRand(SCREEN_HEIGHT));
            break;
        }

        // Ограничиваем спавн границами карты
        spawnPos.x = std::max(0.0f, std::min(spawnPos.x, (float)CollisionMap::GetMapPixelWidth()));
        spawnPos.y = std::max(0.0f, std::min(spawnPos.y, (float)CollisionMap::GetMapPixelHeight()));

        // Проверяем, что спавн не в коллизии
        Vector2 enemySize(30, 30);
        if (CollisionMap::IsCollisionRect(spawnPos, enemySize)) {
            spawnPos = CollisionMap::GetSafePosition(spawnPos, enemySize);
        }

        // Better enemy type selection based on wave
        EnemyType type = EnemyType::BASIC; // Default

        if (wave >= 2) {
            int randomChance = GetRand(100);
            if (randomChance < 50) {
                type = EnemyType::FAST; // 50% chance for FAST enemies from wave 2
            }
        }

        if (wave >= 3) {
            int randomChance = GetRand(100);
            if (randomChance < 30) {
                type = EnemyType::TANK; // 30% chance for TANK enemies from wave 3
            }
            else if (randomChance < 70) {
                type = EnemyType::FAST; // 40% chance for FAST
            }
            // 30% remain BASIC
        }

        if (wave >= 5) {
            int randomChance = GetRand(100);
            if (randomChance < 10) {
                type = EnemyType::ELITE; // 10% chance for ELITE from wave 5
            }
        }

        enemies.push_back(std::make_unique<Enemy>(spawnPos, type));
    }

    void Game::RestartGame() {
        player = std::make_unique<Player>(Vector2(600, 600)); // Центр карты
        bullets.clear();
        enemies.clear();
        score = 0;
        wave = 1;
        enemiesKilled = 0;
        gameOver = false;
        lastShootTime = 0;
        lastEnemySpawn = 0;
        currentState = GameState::PLAYING;

        // Reset camera
        if (camera) {
            Vector2 mapBounds = Vector2(1200, 1200);
            camera->Initialize(player->GetPosition(), mapBounds);
        }
    }

    void Game::Shutdown() {
        // Clear game objects first
        player.reset();
        bullets.clear();
        enemies.clear();
        menu.reset();
        camera.reset();
        backgroundMap.reset();

        // Shutdown systems
        CollisionMap::Shutdown();
        ResourceManager::DestroyInstance();

        // Shutdown DxLib
        DxLib_End();
    }