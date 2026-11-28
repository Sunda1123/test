#include "SettingsScene.h"

#include "../../engine/GameApp.h"
#include "../../engine/SceneRegistry.h"
#include "../../engine/UI/TextRenderer.h"
#include "../../engine/audio/Audio.h"
#include "../../engine/render/Shape.h"
#include "../gameplay/GameData.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace {
void styleToggle(Button& b, bool on) {
    b.SetColors(on ? SDL_Color{38, 132, 92, 255} : SDL_Color{58, 64, 82, 255},
                on ? SDL_Color{56, 172, 122, 255} : SDL_Color{78, 86, 108, 255},
                on ? SDL_Color{26, 96, 68, 255} : SDL_Color{42, 48, 62, 255});
    b.SetTextColor({240, 250, 245, 255});
}
} // namespace

SettingsScene::SettingsScene() : Scene(SceneType::Settings) {
    fullscreenBtn.setRect({628, 186, 112, 44});
    shakeBtn.setRect({628, 256, 112, 44});
    fpsBtn.setRect({628, 326, 112, 44});

    volDownBtn.setRect({552, 396, 52, 44});
    volDownBtn.SetLabel("-", 24);
    volDownBtn.SetColors({58, 64, 82, 255}, {78, 86, 108, 255}, {42, 48, 62, 255});
    volDownBtn.SetTextColor({240, 250, 245, 255});

    volUpBtn.setRect({716, 396, 52, 44});
    volUpBtn.SetLabel("+", 24);
    volUpBtn.SetColors({58, 64, 82, 255}, {78, 86, 108, 255}, {42, 48, 62, 255});
    volUpBtn.SetTextColor({240, 250, 245, 255});

    backBtn.setRect({400, 500, 200, 50});
    backBtn.SetLabel("返回", 22);
    backBtn.SetColors({64, 72, 94, 255}, {86, 96, 122, 255}, {46, 52, 68, 255});
    backBtn.SetTextColor({235, 240, 250, 255});

    refreshLabels();
}

void SettingsScene::refreshLabels() {
    SettingsData& s = settings();
    fullscreenBtn.SetLabel(s.fullscreen ? "开" : "关", 18);
    styleToggle(fullscreenBtn, s.fullscreen);

    shakeBtn.SetLabel(s.screenShake ? "开" : "关", 18);
    styleToggle(shakeBtn, s.screenShake);

    fpsBtn.SetLabel(s.showFps ? "显示" : "隐藏", 16);
    styleToggle(fpsBtn, s.showFps);
}

void SettingsScene::enter() {
    if (app_) app_->setFullscreen(settings().fullscreen);
    Audio::setVolume(settings().volume);
    refreshLabels();
}

void SettingsScene::exit() {}

void SettingsScene::processEvents(const SDL_Event& e) {
    SettingsData& s = settings();

    if (fullscreenBtn.HandleEvent(e)) {
        s.fullscreen = !s.fullscreen;
        if (app_) app_->setFullscreen(s.fullscreen);
        saveSettings();
        refreshLabels();
        Audio::play(Sfx::Click);
    }
    if (shakeBtn.HandleEvent(e)) {
        s.screenShake = !s.screenShake;
        saveSettings();
        refreshLabels();
        Audio::play(Sfx::Click);
    }
    if (fpsBtn.HandleEvent(e)) {
        s.showFps = !s.showFps;
        saveSettings();
        refreshLabels();
        Audio::play(Sfx::Click);
    }
    if (volDownBtn.HandleEvent(e)) {
        s.volume = std::max(0.f, std::round((s.volume - 0.1f) * 10.f) / 10.f);
        Audio::setVolume(s.volume);
        saveSettings();
        Audio::play(Sfx::Click);
    }
    if (volUpBtn.HandleEvent(e)) {
        s.volume = std::min(1.f, std::round((s.volume + 0.1f) * 10.f) / 10.f);
        Audio::setVolume(s.volume);
        saveSettings();
        Audio::play(Sfx::Click);
    }
    if (backBtn.HandleEvent(e) ||
        (e.type == SDL_EVENT_KEY_DOWN && e.key.key == SDLK_ESCAPE)) {
        Audio::play(Sfx::Click);
        requestSceneChange(SceneType::MainMenu);
    }
}

void SettingsScene::update(float dt) {
    (void)dt;
}

void SettingsScene::render(SDL_Renderer* renderer) {
    shape::fillRect(renderer, 0, 0, 1000, 700, {14, 16, 24, 255});

    // 背景网格
    for (int x = 0; x < 1000; x += 80)
        shape::line(renderer, (float)x, 0, (float)x, 700, {30, 35, 48, 120});
    for (int y = 0; y < 700; y += 80)
        shape::line(renderer, 0, (float)y, 1000, (float)y, {30, 35, 48, 120});

    drawTextCentered(renderer, "设置", 500, 58, 46, 244, 248, 255);
    drawTextCentered(renderer, "调整后自动保存，下次启动仍生效", 500, 112, 12, 140, 150, 175);

    shape::fillRoundRect(renderer, 220, 140, 560, 430, 14, {24, 27, 38, 246});
    shape::roundRectOutline(renderer, 220, 140, 560, 430, 14, {70, 80, 104, 230}, 1.f);

    // 行 1：全屏
    drawTextAt(renderer, "全屏显示", 260, 186, 18, 236, 240, 250);
    drawTextAt(renderer, "窗口可自由拉伸，游戏会等比缩放并加黑边", 260, 212, 11, 140, 150, 175);
    fullscreenBtn.Render(renderer);

    // 行 2：屏幕震动
    drawTextAt(renderer, "屏幕震动", 260, 256, 18, 236, 240, 250);
    drawTextAt(renderer, "漏怪 / BOSS 倒下时的镜头抖动", 260, 282, 11, 140, 150, 175);
    shakeBtn.Render(renderer);

    // 行 3：帧率
    drawTextAt(renderer, "显示帧率", 260, 326, 18, 236, 240, 250);
    drawTextAt(renderer, "在顶栏右侧显示实时 FPS，排查卡顿用", 260, 352, 11, 140, 150, 175);
    fpsBtn.Render(renderer);

    // 行 4：音量
    drawTextAt(renderer, "音效音量", 260, 396, 18, 236, 240, 250);
    drawTextAt(renderer, "程序实时合成的音效，没有声卡会自动静音", 260, 422, 11, 140, 150, 175);
    volDownBtn.Render(renderer);
    volUpBtn.Render(renderer);

    char vol[16];
    std::snprintf(vol, sizeof(vol), "%d%%", (int)std::round(settings().volume * 100.f));
    drawTextCentered(renderer, vol, 660, 406, 18, 240, 210, 120);

    backBtn.Render(renderer);

    drawTextCentered(renderer, "设置保存在 exe 旁的 save.json", 500, 620, 11, 100, 110, 135);

    SDL_RenderPresent(renderer);
}

static bool regSettingsScene = [] {
    SceneRegistry::reg(SceneType::Settings, [](SceneType) {
        return std::make_unique<SettingsScene>();
    });
    return true;
}();
