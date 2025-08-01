#include "Menu.h"
#include <math.h>

Menu::Menu()
    : selectedOption(MenuOption::START_GAME)
    , backgroundHandle(-1)
    , titleFontHandle(-1)
    , menuFontHandle(-1)
    , titlePulse(0.0f) {

    // Initialize animation values
    for (int i = 0; i < static_cast<int>(MenuOption::COUNT); i++) {
        menuItemScale[i] = 1.0f;
    }
}

Menu::~Menu() {
    if (backgroundHandle != -1) {
        DeleteGraph(backgroundHandle);
    }
    if (titleFontHandle != -1) {
        DeleteFontToHandle(titleFontHandle);
    }
    if (menuFontHandle != -1) {
        DeleteFontToHandle(menuFontHandle);
    }
}

bool Menu::Initialize() {
    // Simplified - use default fonts for now
    titleFontHandle = -1;
    menuFontHandle = -1;

    // No background image for now
    backgroundHandle = -1;

    return true;
}

MenuOption Menu::Update() {
    HandleInput();
    UpdateAnimations();
    return selectedOption;
}

void Menu::HandleInput() {
    static bool keyPressed = false;

    // Navigation
    if (CheckHitKey(KEY_INPUT_UP) || CheckHitKey(KEY_INPUT_W)) {
        if (!keyPressed) {
            int current = static_cast<int>(selectedOption);
            current = (current - 1 + static_cast<int>(MenuOption::COUNT)) % static_cast<int>(MenuOption::COUNT);
            selectedOption = static_cast<MenuOption>(current);
            keyPressed = true;
        }
    }
    else if (CheckHitKey(KEY_INPUT_DOWN) || CheckHitKey(KEY_INPUT_S)) {
        if (!keyPressed) {
            int current = static_cast<int>(selectedOption);
            current = (current + 1) % static_cast<int>(MenuOption::COUNT);
            selectedOption = static_cast<MenuOption>(current);
            keyPressed = true;
        }
    }
    else {
        keyPressed = false;
    }
}

void Menu::UpdateAnimations() {
    // Update title pulse
    titlePulse += 0.05f;
    if (titlePulse > DX_TWO_PI_F) {
        titlePulse -= DX_TWO_PI_F;
    }

    // Update menu item scales
    for (int i = 0; i < static_cast<int>(MenuOption::COUNT); i++) {
        if (i == static_cast<int>(selectedOption)) {
            menuItemScale[i] += (1.2f - menuItemScale[i]) * 0.1f;
        }
        else {
            menuItemScale[i] += (1.0f - menuItemScale[i]) * 0.1f;
        }
    }
}

void Menu::Draw() const {
    ClearDrawScreen();

    DrawBackground();
    DrawTitle();
    DrawMenuItems();
    DrawControls();

    ScreenFlip();
}

void Menu::DrawBackground() const {
    if (backgroundHandle != -1) {
        DrawGraph(0, 0, backgroundHandle, FALSE);
    }
    else {
        // Draw gradient background
        for (int y = 0; y < SCREEN_HEIGHT; y++) {
            int color = GetColor(0, 0, 50 + (y * 100) / SCREEN_HEIGHT);
            DrawLine(0, y, SCREEN_WIDTH, y, color);
        }

        // Draw some stars
        for (int i = 0; i < 50; i++) {
            int x = (i * 123) % SCREEN_WIDTH;
            int y = (i * 456) % SCREEN_HEIGHT;
            int brightness = 100 + (i * 37) % 155;
            DrawCircle(x, y, 1, GetColor(brightness, brightness, brightness), TRUE);
        }
    }
}

void Menu::DrawTitle() const {
    // Simple title without complex functions
    int titleX = SCREEN_WIDTH / 2 - 100;
    int titleY = 100;

    // Draw title shadow
    DrawString(titleX + 3, titleY + 3, TEXT("2.5D SHOOTER"), GetColor(0, 0, 0));

    // Main title
    DrawString(titleX, titleY, TEXT("2.5D SHOOTER"), GetColor(255, 255, 255));
}

void Menu::DrawMenuItems() const {
    const TCHAR* menuTexts[] = { TEXT("START GAME"), TEXT("OPTIONS"), TEXT("EXIT") };

    for (int i = 0; i < static_cast<int>(MenuOption::COUNT); i++) {
        int y = GetMenuItemY(static_cast<MenuOption>(i));
        int x = SCREEN_WIDTH / 2 - 60;

        // Draw selection indicator
        if (i == static_cast<int>(selectedOption)) {
            DrawBox(x - 20, y - 5, x + 140, y + 25, GetColor(100, 100, 150), FALSE);
            DrawString(x - 30, y, TEXT(">"), GetColor(255, 255, 0));
        }

        // Draw menu item text
        int color = (i == static_cast<int>(selectedOption)) ?
            GetColor(255, 255, 0) : GetColor(200, 200, 200);

        DrawString(x, y, menuTexts[i], color);
    }
}

void Menu::DrawControls() const {
    const TCHAR* controls[] = {
        TEXT("Up/Down - Navigate"),
        TEXT("Enter - Select"),
        TEXT("ESC - Exit")
    };

    int startY = SCREEN_HEIGHT - 80;
    for (int i = 0; i < 3; i++) {
        int x = SCREEN_WIDTH / 2 - 80;
        DrawString(x, startY + i * 20, controls[i], GetColor(150, 150, 150));
    }
}

const TCHAR* Menu::GetMenuItemText(MenuOption option) const {
    switch (option) {
    case MenuOption::START_GAME:
        return TEXT("START GAME");
    case MenuOption::OPTIONS:
        return TEXT("OPTIONS");
    case MenuOption::EXIT:
        return TEXT("EXIT");
    default:
        return TEXT("UNKNOWN");
    }
}

int Menu::GetMenuItemY(MenuOption option) const {
    int baseY = 250;
    int spacing = 50;
    return baseY + static_cast<int>(option) * spacing;
}