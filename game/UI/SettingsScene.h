#pragma once
#include "../../engine/Scene.h"
#include "../../engine/UI/Button.h"
#include <SDL3/SDL.h>

// 设置：全屏 / 屏幕震动 / 帧率显示 / 音量
class SettingsScene : public Scene {
    Button fullscreenBtn;
    Button shakeBtn;
    Button fpsBtn;
    Button volDownBtn;
    Button volUpBtn;
    Button backBtn;

    void refreshLabels();

public:
    SettingsScene();
    void enter() override;
    void exit() override;
    void processEvents(const SDL_Event& e) override;
    void update(float dt) override;
    void render(SDL_Renderer* renderer) override;
};
