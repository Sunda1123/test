#pragma once
#include "../../engine/Scene.h"
#include "../../engine/UI/Button.h"
#include <SDL3/SDL.h>
#include <vector>

// 主菜单：标题 + 开始/设置/联机(占位)/退出 + 历史战绩
class MainMenuScene : public Scene {
    Button startButton;
    Button settingsButton;
    Button lanButton;
    Button quitButton;

    struct Star {
        float x, y, size, speed, phase;
    };
    std::vector<Star> stars;
    float time_ = 0.f;

public:
    MainMenuScene();
    void enter() override;
    void exit() override;
    void processEvents(const SDL_Event& e) override;
    void update(float dt) override;
    void render(SDL_Renderer* renderer) override;
};
