#pragma once
#include "../../engine/Scene.h"
#include "../../engine/UI/Button.h"
#include "../../engine/fx/ParticleSystem.h"
#include <SDL3/SDL.h>

// 结算：胜负 + 本局数据 + 历史纪录 + 再来一局/回主菜单
class ResultScene : public Scene {
    Button retryBtn;
    Button homeBtn;
    ParticleSystem confetti;
    float time_ = 0.f;

    bool isVictory() const;

public:
    explicit ResultScene(SceneType type);

    void enter() override;
    void exit() override;
    void processEvents(const SDL_Event& e) override;
    void update(float dt) override;
    void render(SDL_Renderer* renderer) override;
};
