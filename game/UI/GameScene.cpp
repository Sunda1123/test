#include "GameScene.h"
#include "HUD.h"

#include "../../engine/SceneRegistry.h"
#include "../../engine/UI/TextRenderer.h"
#include "../../engine/audio/Audio.h"
#include "../../engine/math/Math2D.h"
#include "../../engine/render/Shape.h"

#include "../gameplay/Command/PlaceTowerCommand.h"
#include "../gameplay/GameConfig.h"
#include "../gameplay/GameData.h"
#include "../gameplay/GameSession.h"
#include "../gameplay/Monster/MonsterFactory.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <string>

namespace {
SDL_Color panelBg() { return SDL_Color{24, 27, 38, 235}; }
SDL_Color panelBorder() { return SDL_Color{62, 70, 92, 255}; }
SDL_Color accent() { return SDL_Color{255, 196, 80, 255}; }
SDL_Color muted() { return SDL_Color{150, 158, 178, 255}; }
} // namespace

GameScene::GameScene() : Scene(SceneType::SinglePlayer) {
    // 地图路径以 exe 所在目录为基准（build 脚本会把 data/ 拷到 exe 旁边）
    std::string mapPath = "data/filepath.json";
    if (const char* base = SDL_GetBasePath()) mapPath = std::string(base) + "data/filepath.json";

    if (!world.loadMap(mapPath)) {
        std::string msg = "地图加载失败：\n" + mapPath +
                          "\n\n请确认 data/filepath.json 和 game.exe 在同一个目录。";
        SDL_Log("[GameScene] %s", msg.c_str());
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "I坤塔防 · 启动失败", msg.c_str(), nullptr);
        std::exit(1);
    }

    buildUi();
    Audio::setVolume(settings().volume);
    showBanner("准备防守", "用金币建造防御塔，撑过 12 波", {140, 220, 255, 255});
}

void GameScene::buildUi() {
    // 顶栏
    pauseBtn.setRect({904, 12, 76, 40});
    pauseBtn.SetLabel("暂停", 16);
    pauseBtn.SetColors({52, 58, 76, 255}, {74, 82, 106, 255}, {38, 42, 56, 255});
    pauseBtn.SetTextColor({225, 230, 240, 255});

    speedBtn.setRect({820, 12, 76, 40});
    speedBtn.SetLabel("x1", 18);
    speedBtn.SetColors({40, 70, 110, 255}, {60, 96, 145, 255}, {30, 52, 82, 255});
    speedBtn.SetTextColor({220, 240, 255, 255});

    // 侧栏：下一波
    nextWaveBtn.setRect({652, 142, 316, 42});
    nextWaveBtn.SetLabel("下一波", 18);
    nextWaveBtn.SetColors({38, 120, 86, 255}, {54, 155, 110, 255}, {28, 92, 66, 255});
    nextWaveBtn.SetTextColor({235, 255, 240, 255});

    // 底部检视栏
    targetBtn.setRect({596, 592, 116, 40});
    targetBtn.SetLabel("目标:最前", 15);
    targetBtn.SetColors({62, 86, 140, 255}, {84, 112, 175, 255}, {45, 62, 104, 255});
    targetBtn.SetTextColor({230, 238, 255, 255});

    upgradeBtn.setRect({722, 592, 116, 40});
    upgradeBtn.SetLabel("升级", 16);
    upgradeBtn.SetColors({176, 122, 42, 255}, {210, 152, 62, 255}, {132, 90, 30, 255});
    upgradeBtn.SetTextColor({255, 250, 235, 255});

    sellBtn.setRect({848, 592, 116, 40});
    sellBtn.SetLabel("出售", 16);
    sellBtn.SetColors({130, 66, 70, 255}, {165, 88, 92, 255}, {98, 48, 52, 255});
    sellBtn.SetTextColor({255, 238, 238, 255});

    // 暂停面板
    resumeBtn.setRect({360, 296, 280, 48});
    resumeBtn.SetLabel("继续游戏", 22);
    resumeBtn.SetColors({38, 130, 92, 255}, {56, 168, 120, 255}, {28, 98, 70, 255});
    resumeBtn.SetTextColor({240, 255, 246, 255});

    restartBtn.setRect({360, 358, 280, 48});
    restartBtn.SetLabel("重新开始", 22);
    restartBtn.SetColors({176, 122, 42, 255}, {210, 152, 62, 255}, {132, 90, 30, 255});
    restartBtn.SetTextColor({255, 250, 235, 255});

    menuBtn.setRect({360, 420, 280, 48});
    menuBtn.SetLabel("返回主菜单", 22);
    menuBtn.SetColors({64, 68, 84, 255}, {88, 94, 114, 255}, {46, 50, 62, 255});
    menuBtn.SetTextColor({235, 238, 246, 255});

    // 塔商店卡片（2 列 × 3 行）
    const TowerType order[6] = {TowerType::Arrow, TowerType::Cannon, TowerType::Magic,
                                TowerType::Ice, TowerType::Tar, TowerType::Gold};
    for (int i = 0; i < 6; ++i) {
        int col = i % 2;
        int row = i / 2;
        cards[i].type = order[i];
        cards[i].rect = {652.f + col * 158.f, 232.f + row * 90.f, 150.f, 82.f};
    }
}

// ============================================================
//  输入
// ============================================================
void GameScene::processEvents(const SDL_Event& e) {
    if (e.type == SDL_EVENT_MOUSE_MOTION) {
        mouse = {e.motion.x, e.motion.y};
        updateHover();
    } else if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
        mouse = {e.button.x, e.button.y};
        updateHover();
    }

    if (resultRequested) {
        // 结算动画期间按任意键跳过
        if (e.type == SDL_EVENT_KEY_DOWN) resultDelay = 0.f;
        return;
    }

    if (paused) {
        if (resumeBtn.HandleEvent(e)) paused = false;
        if (restartBtn.HandleEvent(e)) requestSceneChange(SceneType::SinglePlayer);
        if (menuBtn.HandleEvent(e)) requestSceneChange(SceneType::MainMenu);
        if (e.type == SDL_EVENT_KEY_DOWN &&
            (e.key.key == SDLK_ESCAPE || e.key.key == SDLK_SPACE || e.key.key == SDLK_P)) {
            paused = false;
        }
        return;
    }

    bool clickedUI = false;

    if (pauseBtn.HandleEvent(e)) { togglePause(); clickedUI = true; }
    if (speedBtn.HandleEvent(e)) { cycleSpeed(); clickedUI = true; }
    if (nextWaveBtn.HandleEvent(e)) { callNextWave(); clickedUI = true; }
    if (upgradeBtn.HandleEvent(e)) { upgradeSelected(); clickedUI = true; }
    if (sellBtn.HandleEvent(e)) { sellSelected(); clickedUI = true; }
    if (targetBtn.HandleEvent(e)) { cycleTarget(); clickedUI = true; }

    // 商店卡片：自己画，所以自己判命中
    if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN && e.button.button == SDL_BUTTON_LEFT) {
        SDL_FPoint pt{e.button.x, e.button.y};
        for (const auto& card : cards) {
            if (!SDL_PointInRectFloat(&pt, &card.rect)) continue;
            selectedType = card.type;
            placing = true;
            selectedIndex = -1;
            clickedUI = true;
            Audio::play(Sfx::Click);
            break;
        }
    }

    // 地图上的左右键
    if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
        float mx = e.button.x, my = e.button.y;
        bool inMap = mx >= kMapX && my >= kMapY &&
                     mx < kMapX + world.map.getWidth() * world.map.getTileSize() &&
                     my < kMapY + world.map.getHeight() * world.map.getTileSize();

        if (e.button.button == SDL_BUTTON_RIGHT) {
            if (placing) placing = false;
            else selectedIndex = -1;
            clickedUI = true;
        } else if (e.button.button == SDL_BUTTON_LEFT && !clickedUI) {
            if (inMap) {
                int ts = world.map.getTileSize();
                int col = (int)((mx - kMapX) / ts);
                int row = (int)((my - kMapY) / ts);
                if (placing) tryPlaceTower(col, row);
                else selectTowerAt(mx, my);
            } else if (!placing) {
                selectedIndex = -1;
            }
        }
    }

    handleKey(e);
}

void GameScene::handleKey(const SDL_Event& e) {
    if (e.type != SDL_EVENT_KEY_DOWN) return;

    switch (e.key.key) {
        case SDLK_ESCAPE:
            if (placing) placing = false;
            else if (selectedIndex >= 0) selectedIndex = -1;
            else togglePause();
            break;
        case SDLK_SPACE:
        case SDLK_P:
            togglePause();
            break;
        case SDLK_F:
            cycleSpeed();
            break;
        case SDLK_U:
            undo();
            break;
        case SDLK_K:
            // 调试快捷键（Ctrl+K 基地 -50 / Ctrl+Shift+K 直接胜利）
            // 只给开发时快速看结算界面用，正常游玩不会误触
            if ((e.key.mod & SDL_KMOD_CTRL) && (e.key.mod & SDL_KMOD_SHIFT)) {
                finishGame(true);
            } else if (e.key.mod & SDL_KMOD_CTRL) {
                world.player.takeBaseDamage(50);
                showToast("调试：基地 -50", {255, 140, 120, 255});
            }
            break;
        case SDLK_1: case SDLK_2: case SDLK_3:
        case SDLK_4: case SDLK_5: case SDLK_6: {
            int idx = (int)(e.key.key - SDLK_1);
            selectedType = (TowerType)idx;
            placing = true;
            selectedIndex = -1;
            Audio::play(Sfx::Click);
            break;
        }
        default:
            break;
    }
}

void GameScene::updateHover() {
    int ts = world.map.getTileSize();
    float localX = mouse.x - kMapX;
    float localY = mouse.y - kMapY;
    int w = world.map.getWidth() * ts;
    int h = world.map.getHeight() * ts;

    mouseInMap = localX >= 0 && localY >= 0 && localX < w && localY < h;
    if (mouseInMap) {
        hoverCol = (int)(localX / ts);
        hoverRow = (int)(localY / ts);
    } else {
        hoverCol = hoverRow = -1;
    }

    hoveredCard = -1;
    SDL_FPoint pt{mouse.x, mouse.y};
    for (int i = 0; i < 6; ++i) {
        if (SDL_PointInRectFloat(&pt, &cards[i].rect)) { hoveredCard = i; break; }
    }
}

// ============================================================
//  更新
// ============================================================
void GameScene::update(float dt) {
    playTime += dt;
    if (shakeTime > 0.f) {
        shakeTime -= dt;
        if (shakeTime <= 0.f) { shakeTime = 0.f; shakeMag = 0.f; }
    }
    if (baseFlash > 0.f) baseFlash -= dt;
    if (bannerTime > 0.f) bannerTime -= dt;
    if (toastTime > 0.f) toastTime -= dt;

    particles.update(dt);

    for (auto& f : floaters) {
        f.pos.y += f.vy * dt;
        f.life -= dt;
    }
    floaters.erase(std::remove_if(floaters.begin(), floaters.end(),
                                  [](const FloatingText& f) { return f.life <= 0.f; }),
                   floaters.end());

    if (resultRequested) {
        resultDelay -= dt;
        if (resultDelay <= 0.f) {
            requestSceneChange(pendingVictory ? SceneType::Victory1 : SceneType::GameOver1);
        }
        return;
    }

    if (paused) return;

    for (int step = 0; step < gameSpeed; ++step) {
        world.update(dt);
        applyWorldEvents(world.consumeEvents());

        if (resultRequested) break;
        if (world.isDefeat()) { finishGame(false); break; }
        if (world.isVictory()) { finishGame(true); break; }
    }

    updateUiLabels();
}

void GameScene::applyWorldEvents(std::vector<WorldEvent> events) {
    for (const auto& e : events) {
        switch (e.type) {
            case WorldEventType::BulletHit:
                particles.burst(e.pos.x, e.pos.y, 3, {255, 228, 150, 190},
                                30.f, 95.f, 0.12f, 0.28f, 1.2f, 2.4f);
                break;

            case WorldEventType::MonsterKilled: {
                SDL_Color c = monsterColor(e.monster);
                int amount = e.monster == MonsterType::BOSS ? 34 : 10;
                particles.burst(e.pos.x, e.pos.y, amount, c, 40.f, 170.f,
                                0.3f, 0.75f, 2.f, 5.f);
                addFloater("+" + std::to_string(e.value), e.pos.x, e.pos.y - 12.f,
                           {255, 216, 92, 255});
                if (e.monster == MonsterType::BOSS) {
                    addShake(8.f, 0.4f, true);
                    showBanner("BOSS 倒下", "最后一波压力骤减", {255, 216, 92, 255});
                } else {
                    Audio::play(Sfx::Hit, 0.5f);
                }
                break;
            }

            case WorldEventType::MonsterLeaked: {
                SDL_FPoint base = world.map.getBasePoint();
                addShake(11.f, 0.38f);
                baseFlash = 0.65f;
                particles.burst(base.x, base.y, 18, {255, 72, 72, 230},
                                60.f, 230.f, 0.35f, 0.8f, 2.f, 5.f);
                addFloater("-" + std::to_string(e.value), base.x, base.y - 24.f,
                           {255, 96, 96, 255});
                showToast("漏怪！基地 -" + std::to_string(e.value) +
                              "（" + monsterName(e.monster) + "）",
                          {255, 120, 110, 255});
                Audio::play(Sfx::Leak);
                break;
            }

            case WorldEventType::WaveStarted: {
                showBanner("第 " + std::to_string(e.wave) + " 波",
                           world.waves.describeWave(e.wave - 1), accent());
                Audio::play(Sfx::Wave);
                break;
            }

            case WorldEventType::TowerFired: {
                switch (e.tower) {
                    case TowerType::Arrow:  Audio::play(Sfx::ShootArrow, 0.55f); break;
                    case TowerType::Cannon: Audio::play(Sfx::ShootCannon, 0.6f); break;
                    case TowerType::Magic:  Audio::play(Sfx::ShootMagic, 0.55f); break;
                    case TowerType::Ice:    Audio::play(Sfx::ShootIce, 0.55f); break;
                    case TowerType::Tar:    Audio::play(Sfx::ShootTar, 0.55f); break;
                    case TowerType::Gold:   Audio::play(Sfx::Click, 0.45f); break;
                }
                break;
            }

            case WorldEventType::Victory:
                finishGame(true);
                break;

            case WorldEventType::Defeat:
                finishGame(false);
                break;
        }
    }
}

void GameScene::finishGame(bool victory) {
    if (resultRequested) return;
    resultRequested = true;
    pendingVictory = victory;
    resultDelay = 1.6f;

    GameSession& s = gameSession();
    s.victory = victory;
    s.waveReached = victory ? world.waves.getTotalWaves()
                            : std::max(1, world.waves.getWaveNumber());
    s.totalWaves = world.waves.getTotalWaves();
    s.kills = world.player.getKills();
    s.leaked = world.player.getLeaked();
    s.towersBuilt = world.player.getTowersBuilt();
    s.goldEarned = world.player.getGoldEarned();
    s.baseHealth = world.player.getBaseHealth();
    s.maxBaseHealth = world.player.getMaxBaseHealth();
    s.duration = world.getElapsed();

    RecordData& rec = records();
    rec.bestWave = std::max(rec.bestWave, s.waveReached);
    rec.bestKills = std::max(rec.bestKills, s.kills);
    if (victory) {
        ++rec.victories;
        if (rec.bestTime <= 0.f || s.duration < rec.bestTime) rec.bestTime = s.duration;
    } else {
        ++rec.defeats;
    }
    saveRecords();

    if (victory) {
        showBanner("防守成功！", "12 波全部清空", {130, 255, 170, 255});
        Audio::play(Sfx::Victory);
    } else {
        showBanner("基地失守", "下一次，多放两座冰塔", {255, 110, 110, 255});
        Audio::play(Sfx::Defeat);
    }
}

// ============================================================
//  操作
// ============================================================
Tower* GameScene::selectedTower() {
    return world.player.getTower(selectedIndex);
}

int GameScene::towerIndexAt(float x, float y) const {
    for (int i = 0; i < (int)world.player.towers.size(); ++i) {
        SDL_FPoint p = world.player.towers[(size_t)i]->getPos();
        float dx = x - (p.x + kMapX);
        float dy = y - (p.y + kMapY);
        if (dx * dx + dy * dy <= 24.f * 24.f) return i;
    }
    return -1;
}

SDL_FPoint GameScene::tileCenter(int col, int row) const {
    int ts = world.map.getTileSize();
    return {col * (float)ts + ts * 0.5f, row * (float)ts + ts * 0.5f};
}

bool GameScene::canPlaceAt(int col, int row) const {
    return world.map.isBuildable(col, row) &&
           world.player.getGold() >= world.player.getTowerCost();
}

void GameScene::tryPlaceTower(int col, int row) {
    if (!world.map.isBuildable(col, row)) {
        showToast("这里不能建造（只能放绿色空地）", {255, 130, 110, 255});
        return;
    }
    int cost = world.player.getTowerCost();
    if (world.player.getGold() < cost) {
        showToast("金币不足，还差 " + std::to_string(cost - world.player.getGold()),
                  {255, 130, 110, 255});
        return;
    }

    SDL_FPoint c = tileCenter(col, row);
    int before = world.player.getTowerCount();
    history.push_back(std::make_unique<PlaceTowerCommand>(&world.player, &world.map,
                                                          col, row, c.x, c.y));
    history.back()->execute();

    if (world.player.getTowerCount() > before) {
        selectedIndex = world.player.getTowerCount() - 1;
        particles.burst(c.x, c.y, 12, {210, 230, 220, 200}, 30.f, 110.f,
                        0.2f, 0.45f, 2.f, 4.f);
        Audio::play(Sfx::Place);
    } else {
        history.pop_back();
        showToast("放塔失败，请再试一次", {255, 130, 110, 255});
    }
}

void GameScene::selectTowerAt(float x, float y) {
    selectedIndex = towerIndexAt(x, y);
    if (selectedIndex >= 0) Audio::play(Sfx::Click, 0.6f);
}

void GameScene::upgradeSelected() {
    Tower* t = selectedTower();
    if (!t) return;
    if (t->isMaxLevel()) {
        showToast("这座塔已经满级了", {180, 210, 255, 255});
        return;
    }
    int cost = t->getUpgradeCost();
    if (world.player.getGold() < cost) {
        showToast("金币不足，升级需要 " + std::to_string(cost), {255, 130, 110, 255});
        return;
    }

    world.player.addGoldRaw(-cost);
    t->upgrade();

    SDL_FPoint p = t->getPos();
    particles.burst(p.x, p.y, 16, {255, 210, 110, 220}, 30.f, 120.f, 0.3f, 0.6f, 2.f, 4.f);
    addFloater("-" + std::to_string(cost), p.x, p.y - 24.f, {255, 200, 110, 255});
    Audio::play(Sfx::Upgrade);
}

void GameScene::sellSelected() {
    Tower* t = selectedTower();
    if (!t) return;

    int refund = t->getSellValue();
    SDL_FPoint p = t->getPos();
    int ts = world.map.getTileSize();
    int col = (int)(p.x / ts);
    int row = (int)(p.y / ts);

    world.player.addGoldRaw(refund);
    world.player.removeTower(selectedIndex);
    world.map.release(col, row);

    // 出售会打乱历史命令里的 towerIndex，简单起见清空撤销栈（安全 > 花哨）
    history.clear();
    selectedIndex = -1;

    particles.burst(p.x, p.y, 14, {255, 200, 120, 190}, 30.f, 110.f, 0.25f, 0.5f, 2.f, 4.f);
    addFloater("+" + std::to_string(refund), p.x, p.y - 20.f, {255, 216, 92, 255});
    showToast("已出售，返还 " + std::to_string(refund) + " 金币");
    Audio::play(Sfx::Sell);
}

void GameScene::cycleTarget() {
    Tower* t = selectedTower();
    if (!t) return;
    t->cycleTargetMode();
    showToast(std::string("索敌策略：") + t->getTargetModeName(), {170, 200, 255, 255});
    Audio::play(Sfx::Click);
}

void GameScene::undo() {
    if (history.empty()) {
        showToast("没有可以撤销的操作");
        return;
    }
    history.back()->undo();
    history.pop_back();
    selectedIndex = -1;
    showToast("已撤销上一步放塔");
    Audio::play(Sfx::Sell, 0.7f);
}

void GameScene::togglePause() {
    paused = !paused;
    if (!paused) updateHover();
    Audio::play(Sfx::Click);
}

void GameScene::cycleSpeed() {
    int idx = 0;
    for (int i = 0; i < 3; ++i)
        if (speedLevels[i] == gameSpeed) idx = i;
    gameSpeed = speedLevels[(idx + 1) % 3];
    Audio::play(Sfx::Click);
}

void GameScene::callNextWave() {
    if (!world.waves.hasNextWave() || world.waves.isSpawning()) return;

    if (world.waves.callNextWave(world.player, world.getSpawnPoint())) {
        int bonus = world.waves.getEarlyCallBonus();
        if (bonus > 0) {
            world.player.addGold(bonus);
            SDL_FPoint spawn = world.getSpawnPoint();
            addFloater("+" + std::to_string(bonus), spawn.x, spawn.y - 30.f,
                       {255, 216, 92, 255});
            showToast("提前叫波，奖励 " + std::to_string(bonus) + " 金币");
        }
    }
}

void GameScene::updateUiLabels() {
    std::string label;
    if (world.waves.isSpawning()) {
        int pct = (int)(world.waves.getWaveProgress() * 100.f);
        label = "出怪中  " + std::to_string(pct) + "%";
        nextWaveBtn.SetEnabled(false);
    } else if (world.waves.hasNextWave()) {
        int cd = (int)std::ceil(world.waves.getCountdown());
        label = "下一波  " + std::to_string(cd) + "s";
        nextWaveBtn.SetEnabled(true);
    } else {
        label = "最后一波";
        nextWaveBtn.SetEnabled(false);
    }
    if (nextWaveBtn.GetLabel() != label) nextWaveBtn.SetLabel(label, 18);

    std::string sp = "x" + std::to_string(gameSpeed);
    if (speedBtn.GetLabel() != sp) speedBtn.SetLabel(sp, 18);

    Tower* t = selectedTower();
    if (!t) {
        upgradeBtn.SetEnabled(false);
        sellBtn.SetEnabled(false);
        targetBtn.SetEnabled(false);
        return;
    }

    if (t->isMaxLevel()) {
        if (upgradeBtn.GetLabel() != "已满级") upgradeBtn.SetLabel("已满级", 16);
        upgradeBtn.SetEnabled(false);
    } else {
        label = "升级 " + std::to_string(t->getUpgradeCost());
        if (upgradeBtn.GetLabel() != label) upgradeBtn.SetLabel(label, 16);
        upgradeBtn.SetEnabled(world.player.getGold() >= t->getUpgradeCost());
    }

    label = "出售 " + std::to_string(t->getSellValue());
    if (sellBtn.GetLabel() != label) sellBtn.SetLabel(label, 16);
    sellBtn.SetEnabled(true);

    label = std::string("目标:") + t->getTargetModeName();
    if (targetBtn.GetLabel() != label) targetBtn.SetLabel(label, 15);
    targetBtn.SetEnabled(true);
}

// ============================================================
//  特效小工具
// ============================================================
void GameScene::addFloater(const std::string& text, float x, float y, SDL_Color color) {
    if (floaters.size() > 64) floaters.erase(floaters.begin());
    floaters.push_back(FloatingText{text, {x, y}, 1.1f, 1.1f, -36.f, color});
}

void GameScene::showToast(const std::string& text, SDL_Color color) {
    toastText = text;
    toastColor = color;
    toastTime = 2.2f;
}

void GameScene::showBanner(const std::string& title, const std::string& sub, SDL_Color color) {
    bannerTitle = title;
    bannerSub = sub;
    bannerColor = color;
    bannerMax = 2.4f;
    bannerTime = bannerMax;
}

void GameScene::addShake(float magnitude, float time, bool force) {
    if (!settings().screenShake && !force) return;
    if (shakeTime <= 0.f) shakeMag = magnitude;
    else shakeMag = std::max(shakeMag, magnitude);
    shakeTime = std::max(shakeTime, time);
}

// ============================================================
//  报名
// ============================================================
static bool regGameScene = [] {
    SceneRegistry::reg(SceneType::SinglePlayer, [](SceneType) {
        return std::make_unique<GameScene>();
    });
    return true;
}();
