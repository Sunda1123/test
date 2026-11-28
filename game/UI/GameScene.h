#pragma once
#include "../../engine/Scene.h"
#include "../../engine/UI/Button.h"
#include "../../engine/fx/ParticleSystem.h"
#include "../gameplay/World/World.h"
#include "../gameplay/Command/Command.h"

#include <array>
#include <memory>
#include <string>
#include <vector>

// 飘字（+12 金币 / -3 基地）
struct FloatingText {
    std::string text;
    SDL_FPoint pos{0, 0};     // 世界坐标（地图左上为 0,0）
    float life = 1.f;
    float maxLife = 1.f;
    float vy = -34.f;
    SDL_Color color{255, 255, 255, 255};
};

// ============================================================
//  GameScene —— 一屏完整的塔防对局
//  职责：输入、界面布局、把 World 的事件翻译成粒子/音效/飘字。
//  玩法数值/规则一律在 World/Player/Wave 里，这里不写"怪怎么走"。
//  绘制实现拆到 GameSceneRender.cpp，避免这个类变成 1500 行巨型文件。
// ============================================================
class GameScene : public Scene {
public:
    GameScene();
    ~GameScene() override = default;

    void processEvents(const SDL_Event& e) override;
    void update(float dt) override;
    void render(SDL_Renderer* renderer) override;

private:
    // ---------- 玩法 ----------
    World world;
    ParticleSystem particles;
    std::vector<std::unique_ptr<Command>> history;

    TowerType selectedType = TowerType::Arrow;
    int selectedIndex = -1;
    bool placing = false;
    bool paused = false;
    int gameSpeed = 1;
    int speedLevels[3] = {1, 2, 3};

    bool resultRequested = false;
    bool pendingVictory = false;
    float resultDelay = 0.f;

    // ---------- 输入 ----------
    SDL_FPoint mouse{0.f, 0.f};
    int hoverCol = -1;
    int hoverRow = -1;
    bool mouseInMap = false;

    // ---------- 布局常量 ----------
    static constexpr float kMapX = 20.f;
    static constexpr float kMapY = 76.f;
    static constexpr float kTopH = 64.f;
    static constexpr float kPanelX = 640.f;
    static constexpr float kPanelY = 76.f;
    static constexpr float kPanelW = 340.f;
    static constexpr float kPanelH = 480.f;
    static constexpr float kInspectY = 568.f;
    static constexpr float kInspectH = 116.f;

    // ---------- UI ----------
    Button pauseBtn;
    Button speedBtn;
    Button nextWaveBtn;
    Button upgradeBtn;
    Button sellBtn;
    Button targetBtn;
    Button resumeBtn;
    Button restartBtn;
    Button menuBtn;

    struct ShopCard {
        TowerType type;
        SDL_FRect rect;
    };
    std::array<ShopCard, 6> cards{};
    int hoveredCard = -1;

    // ---------- 特效/提示 ----------
    std::vector<FloatingText> floaters;
    float playTime = 0.f;
    float shakeTime = 0.f;
    float shakeMag = 0.f;
    float baseFlash = 0.f;
    float bannerTime = 0.f;
    float bannerMax = 1.f;
    std::string bannerTitle;
    std::string bannerSub;
    SDL_Color bannerColor{255, 255, 255, 255};
    float toastTime = 0.f;
    std::string toastText;
    SDL_Color toastColor{255, 210, 110, 255};

    // ---------- 事件/状态辅助 ----------
    void buildUi();
    void handleKey(const SDL_Event& e);
    void updateHover();
    void updateUiLabels();
    void tryPlaceTower(int col, int row);
    void selectTowerAt(float x, float y);
    void upgradeSelected();
    void sellSelected();
    void cycleTarget();
    void undo();
    void togglePause();
    void cycleSpeed();
    void callNextWave();
    void finishGame(bool victory);
    void applyWorldEvents(std::vector<WorldEvent> events);

    void addFloater(const std::string& text, float x, float y, SDL_Color color);
    void showToast(const std::string& text, SDL_Color color = {255, 210, 110, 255});
    void showBanner(const std::string& title, const std::string& sub, SDL_Color color);
    void addShake(float magnitude, float time, bool force = false);

    Tower* selectedTower();
    int towerIndexAt(float x, float y) const;
    SDL_FPoint tileCenter(int col, int row) const;
    bool canPlaceAt(int col, int row) const;

    // ---------- 绘制（GameSceneRender.cpp） ----------
    void drawWorldLayer(SDL_Renderer* r, float sx, float sy);
    void drawMapDecor(SDL_Renderer* r, float ox, float oy);
    void drawTower(SDL_Renderer* r, const Tower& t, float ox, float oy, bool selected);
    void drawMonster(SDL_Renderer* r, const Monster& m, float ox, float oy);
    void drawBullet(SDL_Renderer* r, const Bullet& b, float ox, float oy);
    void drawPlacementGhost(SDL_Renderer* r, float ox, float oy);
    void drawTopBar(SDL_Renderer* r);
    void drawSidePanel(SDL_Renderer* r);
    void drawInspector(SDL_Renderer* r);
    void drawShopCard(SDL_Renderer* r, int index);
    void drawBannerAndToast(SDL_Renderer* r);
    void drawPauseOverlay(SDL_Renderer* r);
    void drawFloaters(SDL_Renderer* r, float ox, float oy);
};
