#include "ResultScene.h"

#include "../../engine/GameApp.h"
#include "../../engine/SceneRegistry.h"
#include "../../engine/UI/TextRenderer.h"
#include "../../engine/audio/Audio.h"
#include "../../engine/render/Shape.h"
#include "../gameplay/GameData.h"
#include "../gameplay/GameSession.h"

#include <cstdio>
#include <string>

ResultScene::ResultScene(SceneType type) : Scene(type) {
    retryBtn.setRect({255, 508, 220, 54});
    retryBtn.SetLabel("再来一局", 22);
    retryBtn.SetColors({38, 132, 92, 255}, {56, 172, 122, 255}, {26, 96, 68, 255});
    retryBtn.SetTextColor({240, 255, 246, 255});

    homeBtn.setRect({525, 508, 220, 54});
    homeBtn.SetLabel("回主菜单", 22);
    homeBtn.SetColors({64, 72, 94, 255}, {86, 96, 122, 255}, {46, 52, 68, 255});
    homeBtn.SetTextColor({235, 240, 250, 255});
}

void ResultScene::enter() {
    if (!isVictory()) return;

    // 胜利彩带：从屏幕上方一排"喷口"往下撒
    const SDL_Color colors[4] = {{255, 214, 92, 255}, {110, 230, 160, 255},
                                 {120, 190, 255, 255}, {240, 130, 220, 255}};
    for (int i = 0; i < 8; ++i) {
        confetti.burst(70.f + i * 120.f, -12.f, 24, colors[i % 4], 20.f, 90.f,
                       2.0f, 3.8f, 2.f, 5.f, 95.f);
    }
}

void ResultScene::exit() {}

void ResultScene::processEvents(const SDL_Event& e) {
    if (retryBtn.HandleEvent(e)) {
        Audio::play(Sfx::Click);
        requestSceneChange(SceneType::SinglePlayer);
    }
    if (homeBtn.HandleEvent(e)) {
        Audio::play(Sfx::Click);
        requestSceneChange(SceneType::MainMenu);
    }
    if (e.type == SDL_EVENT_KEY_DOWN) {
        if (e.key.key == SDLK_RETURN || e.key.key == SDLK_SPACE || e.key.key == SDLK_KP_ENTER)
            requestSceneChange(SceneType::SinglePlayer);
        if (e.key.key == SDLK_ESCAPE) requestSceneChange(SceneType::MainMenu);
    }
}

void ResultScene::update(float dt) {
    time_ += dt;
    confetti.update(dt);
}

void ResultScene::render(SDL_Renderer* renderer) {
    bool win = isVictory();
    shape::fillRect(renderer, 0, 0, 1000, 700, win ? SDL_Color{10, 22, 16, 255}
                                                   : SDL_Color{26, 10, 14, 255});

    // 顶部氛围光：几条渐隐色带
    for (int i = 0; i < 6; ++i) {
        SDL_Color c = win ? SDL_Color{(Uint8)(30 + i * 4), (Uint8)(90 + i * 8),
                                      (Uint8)(60 + i * 4), (Uint8)(70 - i * 10)}
                          : SDL_Color{(Uint8)(110 + i * 6), (Uint8)(30 + i * 3),
                                      (Uint8)(40 + i * 3), (Uint8)(65 - i * 9)};
        shape::fillRect(renderer, 0, (float)i * 26.f, 1000, 26, c);
    }

    if (win) confetti.render(renderer);

    // 主面板
    shape::fillRoundRect(renderer, 200, 100, 600, 500, 16, {22, 26, 38, 246});
    shape::roundRectOutline(renderer, 200, 100, 600, 500, 16,
                            win ? SDL_Color{90, 210, 140, 220} : SDL_Color{220, 90, 100, 220}, 2.f);

    const GameSession& s = gameSession();
    const char* title = win ? "防守成功！" : "基地失守";
    SDL_Color titleColor = win ? SDL_Color{130, 245, 170, 255} : SDL_Color{255, 120, 120, 255};

    drawTextCentered(renderer, title, 500, 128, 44, titleColor.r, titleColor.g, titleColor.b);
    char sub[160];
    std::snprintf(sub, sizeof(sub), "%s  ·  到达第 %d / %d 波",
                  win ? "12 波全部清空" : "先喘口气，下一局会更好",
                  s.waveReached, s.totalWaves > 0 ? s.totalWaves : 12);
    drawTextCentered(renderer, sub, 500, 186, 13, 170, 180, 205);

    shape::fillRect(renderer, 260, 214, 480, 1, {70, 80, 104, 220});

    // 数据行
    int minutes = (int)(s.duration / 60.f);
    int seconds = (int)(s.duration) % 60;
    char timeBuf[32];
    std::snprintf(timeBuf, sizeof(timeBuf), "%02d:%02d", minutes, seconds);

    struct Row { const char* label; std::string value; };
    Row rows[7] = {
        {"击杀怪物", std::to_string(s.kills)},
        {"漏怪数量", std::to_string(s.leaked)},
        {"建造防御塔", std::to_string(s.towersBuilt)},
        {"赚取金币", std::to_string(s.goldEarned)},
        {"基地剩余", std::to_string(s.baseHealth) + " / " + std::to_string(s.maxBaseHealth)},
        {"用时", timeBuf},
        {"本局结果", win ? "胜利" : "失败"},
    };

    for (int i = 0; i < 7; ++i) {
        float y = 234.f + i * 32.f;
        drawTextAt(renderer, rows[i].label, 280, (int)y, 14, 150, 160, 185);
        int w = 0, h = 0;
        measureText(rows[i].value, 15, &w, &h);
        drawTextAt(renderer, rows[i].value, 720 - w, (int)y, 15,
                   (i == 6) ? titleColor.r : 230, (i == 6) ? titleColor.g : 236,
                   (i == 6) ? titleColor.b : 248);
    }

    // 历史纪录
    const RecordData& rec = records();
    shape::fillRoundRect(renderer, 250, 462, 500, 34, 6, {30, 35, 50, 220});
    char recBuf[160];
    std::snprintf(recBuf, sizeof(recBuf), "历史最佳：第 %d 波  ·  单局最多击杀 %d",
                  rec.bestWave, rec.bestKills);
    drawTextCentered(renderer, recBuf, 500, 470, 12, 190, 200, 225);

    retryBtn.Render(renderer);
    homeBtn.Render(renderer);

    drawTextCentered(renderer, "Enter 再来一局  ·  Esc 回主菜单", 500, 620, 11, 105, 115, 140);

    SDL_RenderPresent(renderer);
}

bool ResultScene::isVictory() const {
    return getType() == SceneType::Victory1 || getType() == SceneType::Victory2;
}

static bool regResultScene = [] {
    SceneRegistry::reg(SceneType::GameOver1, [](SceneType t) { return std::make_unique<ResultScene>(t); });
    SceneRegistry::reg(SceneType::Victory1,  [](SceneType t) { return std::make_unique<ResultScene>(t); });
    SceneRegistry::reg(SceneType::GameOver2, [](SceneType t) { return std::make_unique<ResultScene>(t); });
    SceneRegistry::reg(SceneType::Victory2,  [](SceneType t) { return std::make_unique<ResultScene>(t); });
    return true;
}();
