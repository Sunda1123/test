#include "WaveManager.h"
#include "../Player/Player.h"
#include "../Monster/MonsterFactory.h"

#include <algorithm>
#include <cstdio>

WaveManager::WaveManager() { buildWaves(); }

void WaveManager::buildWaves() {
    waves_.clear();

    // 12 波，从"送分"到"打 BOSS"。数字都在这儿，调难度只改这里。
    waves_.push_back({{{MonsterType::ORDINARY, 8, 0.85f}}, 1.00f, 1.f});                       // 1
    waves_.push_back({{{MonsterType::ORDINARY, 10, 0.70f},
                       {MonsterType::FAST, 4, 0.60f}}, 1.00f, 1.f});                          // 2
    waves_.push_back({{{MonsterType::FAST, 12, 0.50f}}, 1.00f, 1.f});                          // 3
    waves_.push_back({{{MonsterType::ORDINARY, 8, 0.65f},
                       {MonsterType::TANK, 3, 1.40f}}, 1.10f, 1.f});                          // 4
    waves_.push_back({{{MonsterType::ORDINARY, 10, 0.60f},
                       {MonsterType::SPLIT, 5, 0.80f}}, 1.15f, 1.f});                         // 5
    waves_.push_back({{{MonsterType::TANK, 6, 1.20f},
                       {MonsterType::FAST, 8, 0.45f}}, 1.20f, 1.f});                          // 6
    waves_.push_back({{{MonsterType::SPLIT, 10, 0.60f},
                       {MonsterType::POISON, 4, 0.80f}}, 1.25f, 1.f});                        // 7
    waves_.push_back({{{MonsterType::FAST, 8, 0.40f},
                       {MonsterType::BOM, 4, 0.90f}}, 1.30f, 1.f});                           // 8
    waves_.push_back({{{MonsterType::TANK, 10, 1.00f},
                       {MonsterType::ORDINARY, 10, 0.50f}}, 1.35f, 1.f});                     // 9
    waves_.push_back({{{MonsterType::SPLIT, 12, 0.55f},
                       {MonsterType::POISON, 6, 0.70f}}, 1.45f, 1.f});                        // 10
    waves_.push_back({{{MonsterType::BOM, 8, 0.75f},
                       {MonsterType::TANK, 8, 0.90f},
                       {MonsterType::FAST, 8, 0.35f}}, 1.55f, 1.f});                          // 11
    waves_.push_back({{{MonsterType::BOSS, 1, 1.00f},
                       {MonsterType::ORDINARY, 10, 0.45f},
                       {MonsterType::TANK, 6, 0.80f}}, 1.00f, 1.f});                          // 12
}

int WaveManager::update(float dt, Player& player, SDL_FPoint spawnPoint) {
    int started = 0;

    // 1. 没在出怪 + 还有下一波 → 倒计时
    if (!spawning_ && hasNextWave()) {
        countdown_ -= dt;
        if (countdown_ <= 0.f) started = startWave(nextWave_, player, spawnPoint);
    }

    // 2. 出怪中：按 gap 一只一只放
    if (spawning_) {
        spawnTimer_ -= dt;
        int guard = 0;
        while (spawning_ && spawnTimer_ <= 0.f && guard++ < 64) {
            const WaveDef& w = waves_[(size_t)(nextWave_ - 1)];
            if (groupIndex_ >= (int)w.groups.size()) {
                spawning_ = false;
                break;
            }
            const WaveGroup& g = w.groups[(size_t)groupIndex_];
            if (spawnedInGroup_ < g.count) {
                player.spawnMonster(g.type, spawnPoint.x, spawnPoint.y, w.hpMul, w.speedMul);
                ++spawnedInGroup_;
                ++spawnedTotal_;
                spawnTimer_ += std::max(0.12f, g.gap);
            } else {
                ++groupIndex_;
                spawnedInGroup_ = 0;
                spawnTimer_ += 0.45f;   // 小队之间的呼吸
            }
        }

        if (groupIndex_ >= (int)waves_[(size_t)(nextWave_ - 1)].groups.size()) {
            spawning_ = false;
        }
        if (!spawning_) {
            countdown_ = hasNextWave() ? cfg::WAVE_CLEAR_COUNTDOWN : 0.f;
        }
    }

    return started;
}

int WaveManager::startWave(int index, Player& player, SDL_FPoint spawnPoint) {
    if (index < 0 || index >= (int)waves_.size()) return 0;

    (void)player;
    (void)spawnPoint;

    spawning_ = true;
    groupIndex_ = 0;
    spawnedInGroup_ = 0;
    spawnTimer_ = 0.f;   // 立刻出第一只（update 的循环会处理）
    countdown_ = 0.f;
    spawnedTotal_ = 0;
    totalInWave_ = 0;
    for (const auto& g : waves_[(size_t)index].groups) totalInWave_ += g.count;

    ++nextWave_;         // 这一波算"已开始"
    return index + 1;
}

bool WaveManager::callNextWave(Player& player, SDL_FPoint spawnPoint) {
    if (spawning_ || !hasNextWave()) return false;
    earlyCallBonus_ = (int)(std::max(0.f, countdown_) * cfg::EARLY_CALL_BONUS_PER_SEC);
    startWave(nextWave_, player, spawnPoint);
    return true;
}

int WaveManager::getWaveNumber() const {
    int n = (int)std::min<size_t>((size_t)std::max(0, nextWave_), waves_.size());
    return std::max(1, n);   // 开局还没出怪时，UI 显示"第 1 / 12 波"而不是 0
}

float WaveManager::getWaveProgress() const {
    if (totalInWave_ <= 0) return 0.f;
    return std::min(1.f, (float)spawnedTotal_ / (float)totalInWave_);
}

std::string WaveManager::describeWave(int index) const {
    if (index < 0 || index >= (int)waves_.size()) return "";
    std::string s;
    for (const auto& g : waves_[(size_t)index].groups) {
        if (!s.empty()) s += "  ";
        char buf[64];
        std::snprintf(buf, sizeof(buf), "%d×", g.count);
        s += buf;
        s += monsterName(g.type);
    }
    return s;
}

std::string WaveManager::describeNextWave() const {
    if (!hasNextWave()) return "最后一波已出发";
    return describeWave(nextWave_);
}
