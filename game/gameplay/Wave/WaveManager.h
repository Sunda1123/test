#pragma once
#include <SDL3/SDL.h>
#include <string>
#include <vector>

#include "../Monster/Monster.h"
#include "../GameConfig.h"

class Player;

// 一波里的一个"小队"：同一种怪、连出 count 只、每只间隔 gap 秒
struct WaveGroup {
    MonsterType type;
    int count;
    float gap;
};

// 一整波：若干小队依次出，外加整体血量/速度倍率（后期波次更强）
struct WaveDef {
    std::vector<WaveGroup> groups;
    float hpMul = 1.f;
    float speedMul = 1.f;
};

// ============================================================
//  WaveManager —— 出怪节奏的唯一负责人
//
//  状态机只有两个格子：
//    [倒计时] --时间到/提前叫--> [出怪中] --这一波出完--> [倒计时]
//  最后一波出完 → allSpawned()，World 再等场上怪清空就判胜利。
// ============================================================
class WaveManager {
public:
    WaveManager();

    // 每帧推进；返回"这一帧开始了第几波"（0=没开新波，World 用来发事件）
    int update(float dt, Player& player, SDL_FPoint spawnPoint);

    // 提前叫下一波：成功返回 true（奖励金币见 getEarlyCallBonus）
    bool callNextWave(Player& player, SDL_FPoint spawnPoint);
    int getEarlyCallBonus() const { return earlyCallBonus_; }

    int getWaveNumber() const;        // 当前/最近开始的波（1 基；开局准备期显示 1）
    int getTotalWaves() const { return (int)waves_.size(); }
    int getCountdown() const { return (int)countdown_; }   // 离下一波还有几秒（出怪中=0）
    bool isSpawning() const { return spawning_; }
    bool hasNextWave() const { return nextWave_ < (int)waves_.size(); }
    bool allSpawned() const { return nextWave_ >= (int)waves_.size() && !spawning_; }
    float getWaveProgress() const;    // 本波已出/总数（0~1）
    int getNextWaveNumber() const { return nextWave_ + 1; }

    // UI 预览："下一波：6×坦克  8×快跑怪"
    std::string describeNextWave() const;
    std::string describeWave(int index) const;

private:
    int startWave(int index, Player& player, SDL_FPoint spawnPoint);
    void buildWaves();

    std::vector<WaveDef> waves_;
    int nextWave_ = 0;                // 下一波的下标（0 基）
    bool spawning_ = false;
    int groupIndex_ = 0;
    int spawnedInGroup_ = 0;
    float spawnTimer_ = 0.f;
    int totalInWave_ = 0;
    int spawnedTotal_ = 0;
    float countdown_ = cfg::FIRST_WAVE_COUNTDOWN;
    int earlyCallBonus_ = 0;
};
