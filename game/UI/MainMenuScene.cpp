#include "MainMenuScene.h"

#include "../../engine/GameApp.h"
#include "../../engine/SceneRegistry.h"
#include "../../engine/UI/TextRenderer.h"
#include "../../engine/audio/Audio.h"
#include "../../engine/render/Shape.h"
#include "../gameplay/GameData.h"

#include <cmath>
#include <cstdio>
#include <random>

MainMenuScene::MainMenuScene() : Scene(SceneType::MainMenu) {
    startButton.setRect({370, 240, 260, 56});
    startButton.SetLabel("开始游戏", 26);
    startButton.SetColors({38, 132, 92, 255}, {56, 172, 122, 255}, {26, 96, 68, 255});
    startButton.SetTextColor({240, 255, 246, 255});

    settingsButton.setRect({370, 312, 260, 52});
    settingsButton.SetLabel("设置", 22);
    settingsButton.SetColors({52, 62, 88, 255}, {74, 88, 120, 255}, {36, 44, 62, 255});
    settingsButton.SetTextColor({230, 238, 255, 255});

    lanButton.setRect({370, 380, 260, 52});
    lanButton.SetLabel("局域网联机（开发中）", 18);
    lanButton.SetColors({38, 42, 54, 255}, {38, 42, 54, 255}, {38, 42, 54, 255});
    lanButton.SetTextColor({130, 138, 158, 255});
    lanButton.SetEnabled(false);

    quitButton.setRect({370, 448, 260, 52});
    quitButton.SetLabel("退出游戏", 22);
    quitButton.SetColors({104, 52, 60, 255}, {138, 70, 78, 255}, {78, 38, 44, 255});
    quitButton.SetTextColor({255, 236, 238, 255});

    std::mt19937 rng(0xBEEF);
    std::uniform_real_distribution<float> dx(0.f, 1000.f);
    std::uniform_real_distribution<float> dy(0.f, 700.f);
    std::uniform_real_distribution<float> ds(1.f, 2.6f);
    std::uniform_real_distribution<float> dv(4.f, 16.f);
    std::uniform_real_distribution<float> dp(0.f, 6.28f);
    for (int i = 0; i < 70; ++i) {
        stars.push_back({dx(rng), dy(rng), ds(rng), dv(rng), dp(rng)});
    }
}

void MainMenuScene::enter() {}
void MainMenuScene::exit() {}

void MainMenuScene::processEvents(const SDL_Event& e) {
    if (startButton.HandleEvent(e)) {
        Audio::play(Sfx::Click);
        requestSceneChange(SceneType::SinglePlayer);
    }
    if (settingsButton.HandleEvent(e)) {
        Audio::play(Sfx::Click);
        requestSceneChange(SceneType::Settings);
    }
    if (quitButton.HandleEvent(e)) {
        Audio::play(Sfx::Click);
        if (app_) app_->quit();
    }
    // lanButton 是 disabled 的，HandleEvent 永远返回 false（占位，等联机做完再开）
    lanButton.HandleEvent(e);
}

void MainMenuScene::update(float dt) {
    time_ += dt;
    for (auto& s : stars) {
        s.y += s.speed * dt;
        if (s.y > 700.f) {
            s.y = -4.f;
            s.x = std::fmod(s.x + 137.f, 1000.f);
        }
    }
}

void MainMenuScene::render(SDL_Renderer* renderer) {
    // 背景：深蓝黑 + 缓慢移动的网格，营造"引擎感"
    shape::fillRect(renderer, 0, 0, 1000, 700, {13, 15, 22, 255});

    float off = std::fmod(time_ * 9.f, 80.f);
    for (float x = -80.f + off; x < 1000.f; x += 80.f)
        shape::line(renderer, x, 0, x, 700, {34, 40, 56, 120});
    for (float y = -80.f + off * 0.6f; y < 700.f; y += 80.f)
        shape::line(renderer, 0, y, 1000, y, {34, 40, 56, 120});

    // 星点
    for (const auto& s : stars) {
        float tw = 0.55f + 0.45f * std::sin(time_ * 2.f + s.phase);
        shape::fillCircle(renderer, s.x, s.y, s.size, {150, 190, 230, (Uint8)(90 * tw)});
    }

    // 两侧装饰：缓慢旋转的能量环
    for (int side = 0; side < 2; ++side) {
        float cx = side == 0 ? 130.f : 870.f;
        float cy = 360.f;
        float pulse = 0.5f + 0.5f * std::sin(time_ * 1.3f + side * 2.f);
        for (int i = 0; i < 3; ++i) {
            shape::circleOutline(renderer, cx, cy, 48.f + i * 26.f + pulse * 4.f,
                                 {70, 120, 170, (Uint8)(60 - i * 14)}, 48);
        }
        shape::fillCircle(renderer, cx, cy, 22.f, {40, 90, 130, (Uint8)(100 + pulse * 50)});
        shape::circleOutline(renderer, cx, cy, 22.f, {130, 200, 240, 150}, 32);
    }

    // 标题
    drawTextCentered(renderer, "I坤塔防", 503, 94, 58, 0, 0, 0, 170);
    drawTextCentered(renderer, "I坤塔防", 500, 90, 58, 244, 248, 255);
    drawTextCentered(renderer, "2D 塔防 · 手搓引擎 · C++17 + SDL3", 500, 168, 14, 150, 165, 195);

    startButton.Render(renderer);
    settingsButton.Render(renderer);
    lanButton.Render(renderer);
    quitButton.Render(renderer);

    // 历史战绩
    const RecordData& rec = records();
    shape::fillRoundRect(renderer, 240, 528, 520, 52, 8, {24, 28, 40, 220});
    shape::roundRectOutline(renderer, 240, 528, 520, 52, 8, {60, 70, 92, 220}, 1.f);
    char buf[160];
    std::snprintf(buf, sizeof(buf), "最佳：第 %d 波  ·  通关 %d 次  ·  失败 %d 次",
                  rec.bestWave, rec.victories, rec.defeats);
    drawTextCentered(renderer, buf, 500, 542, 13, 210, 218, 238);

    drawTextCentered(renderer, "12 波 · 6 种塔 · 7 种怪 · 1 个 BOSS", 500, 620, 12,
                     110, 120, 145);
    drawTextCentered(renderer, "v2.0  ·  Made with SDL3", 500, 648, 11, 85, 94, 116);

    SDL_RenderPresent(renderer);
}

static bool regMainMenuScene = [] {
    SceneRegistry::reg(SceneType::MainMenu, [](SceneType) {
        return std::make_unique<MainMenuScene>();
    });
    return true;
}();
