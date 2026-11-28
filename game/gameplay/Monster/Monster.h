#pragma once
#include <SDL3/SDL.h>
#include <memory>
#include <vector>

// ============================================================
//  Monster 基类（v2）
//  · 数值/颜色/半径/漏怪伤害都收到基类里，派生类只管填自己的数
//  · onDeath 可以"留下遗产"（分裂怪生小怪），World 负责统一接生
//  · 受击白闪、减速层数、灼烧状态都变成可查询的视觉信息
// ============================================================

enum class MonsterType { ORDINARY, TANK, FAST, SPLIT, BOM, POISON, BOSS };

class Monster {
protected:
    MonsterType type;
    SDL_FPoint pos{0, 0};
    float hp = 100.f;
    float maxHp = 100.f;
    float baseSpeed = 60.f;
    float speed = 60.f;
    int currentWaypoint = 0;
    float slowTimer = 0.f;
    int slowStacks = 0;
    float dotDps = 0.f;
    float dotTimer = 0.f;
    int rewardGold = 0;

    // 外观 / 规则
    float radius = 10.f;
    SDL_Color color{220, 80, 70, 255};
    int leakDamage = 1;             // 漏到基地扣多少血
    float leakPoisonDps = 0.f;      // 漏怪后给基地挂的毒（毒怪）
    float leakPoisonTime = 0.f;
    float hitFlash = 0.f;           // 受击白闪剩余时间（纯视觉）
    SDL_FPoint facing{1.f, 0.f};    // 朝向（渲染眼睛/身体朝向用）
    int id = 0;                     // 唯一编号（子弹用它记"打过谁"，比裸指针安全）

public:
    Monster(MonsterType type, float x, float y);
    virtual ~Monster() = default;

    virtual void update(float dt, const std::vector<SDL_FPoint>& path);
    virtual void onDeath(std::vector<std::unique_ptr<Monster>>& reinforcements) {
        (void)reinforcements;   // 默认：死了就死了，不留遗产
    }

    void takeDamage(float amount);
    void applySlow(float factor, float duration);
    void applyDot(float dps, float duration);
    void scaleStats(float hpMul, float speedMul);
    void setWaypoint(int index) { currentWaypoint = index; }

    bool hasReachedEnd(const std::vector<SDL_FPoint>& path) const {
        return currentWaypoint >= (int)path.size();
    }

    // getters（UI/索敌/渲染都从这里拿，别再直接摸 protected）
    const SDL_FPoint& getPos() const { return pos; }
    SDL_FPoint getFacing() const { return facing; }
    float getHp() const { return hp; }
    float getMaxHp() const { return maxHp; }
    float getHpRatio() const { return maxHp > 0.f ? hp / maxHp : 0.f; }
    float getSpeed() const { return speed; }
    MonsterType getType() const { return type; }
    int getWaypointIndex() const { return currentWaypoint; }
    int getId() const { return id; }
    int getRewardGold() const { return rewardGold; }
    float getRadius() const { return radius; }
    SDL_Color getColor() const { return color; }
    int getLeakDamage() const { return leakDamage; }
    float getLeakPoisonDps() const { return leakPoisonDps; }
    float getLeakPoisonTime() const { return leakPoisonTime; }
    float getHitFlash() const { return hitFlash; }
    bool isSlowed() const { return slowTimer > 0.f; }
    bool isBurning() const { return dotTimer > 0.f; }
    bool isBoss() const { return type == MonsterType::BOSS; }

    // 索敌"最前者"用：路点索引足够区分，同索引再看离下一个路点多近
    float getProgress() const { return (float)currentWaypoint; }
};
