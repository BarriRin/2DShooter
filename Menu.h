#pragma once
#include "DxLib.h"
#include "GameState.h"

enum class MenuOption {
    START_GAME,
    OPTIONS,
    EXIT,
    COUNT
};

class Menu {
private:
    MenuOption selectedOption;
    int backgroundHandle;
    int titleFontHandle;
    int menuFontHandle;

    // Animation
    float titlePulse;
    float menuItemScale[static_cast<int>(MenuOption::COUNT)];

public:
    Menu();
    ~Menu();

    bool Initialize();
    MenuOption Update();
    void Draw() const;

private:
    void HandleInput();
    void UpdateAnimations();
    void DrawBackground() const;
    void DrawTitle() const;
    void DrawMenuItems() const;
    void DrawControls() const;

    // Utility
    const TCHAR* GetMenuItemText(MenuOption option) const;
    int GetMenuItemY(MenuOption option) const;
};