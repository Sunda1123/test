#pragma once
#include <SDL3/SDL.h>
#include <string>
#include <vector>

#include "../Map/Map.h"
#include "../Player/Player.h"
#include "../Wave/WaveManager.h"

// ============================================================
//  玩法事件：World 把"这一帧发生了什么"打包给界面层
//  好处：World 完全不认识 SDL 渲染/粒子/音效，
//        GameScene 想放火花就放火花，想静音就静音。
// ============================================================
enum class WorldEventType {
    BulletHit,      // 子弹命中（pos=命中点）
    MonsterKilled,  // 杀怪（value=赏金，monster=种类）
    MonsterLeaked,  // 漏怪（value=扣的基地血，monster=种类）
    WaveStarted,    // 新一波开始（wave=第几波）
    TowerFired,     // 塔开火/金库产钱（tower=塔种类，音效用）
    Victory,        // 通关
    Defeat,         // 基地失守
};

struct WorldEvent {
    WorldEventType type;
    SDL_FPoint pos{0, 0};
    int value = 0;
    MonsterType monster = MonsterType::ORDINARY;
    int wave = 0;
    TowerType tower = TowerType::Arrow;
};

// ============================================================
//  World：玩法大本营（gameplay 层）
//  持地图 + 玩家 + 波次管理器，每帧按固定顺序推进：
//   出怪 → 中毒结算 → 怪走 → 塔打 → 子弹飞 → 清理/结算 → 判定胜负
//  界面层只读事件、只画快照，不写玩法状态。
// ============================================================
class World {
public:
    Map map;
    Player player;
    WaveManager waves;

    bool loadMap(const std::string& filepath);
    void update(float dt);

    // 事件（每帧取走一次，取完清空）
    std::vector<WorldEvent> consumeEvents();

    bool isVictory() const { return victory_; }
    bool isDefeat() const { return player.getBaseHealth() <= 0; }
    float getElapsed() const { return elapsed_; }
    int getAliveCount() const { return (int)player.monsters.size(); }
    SDL_FPoint getSpawnPoint() const;

private:
    std::vector<WorldEvent> events_;
    float elapsed_ = 0.f;
    bool victory_ = false;
    bool defeatEmitted_ = false;

    void emit(WorldEventType type, SDL_FPoint pos, int value = 0,
              MonsterType monster = MonsterType::ORDINARY, int wave = 0,
              TowerType tower = TowerType::Arrow);
};
