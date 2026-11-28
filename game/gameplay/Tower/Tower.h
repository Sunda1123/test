#pragma once
#include <SDL3/SDL.h>
#include <memory>
#include <vector>

#include "../GameConfig.h"
#include "../Monster/Monster.h"

class Player;   // act 只用到 Player&，.cpp 里再 include 完整定义
class Bullet;   // fireBullet 返回 unique_ptr<Bullet>，.cpp 里再见完整定义

enum class TowerType { Arrow, Cannon, Magic, Ice, Tar, Gold };

// 索敌策略：最前（快漏的优先）/ 最强（血最厚的优先）/ 最近
enum class TargetMode { First, Strongest, Nearest };

// ============================================================
//  Tower 基类（v2）
//  新增：索敌策略、等级上限、出售价值、炮塔朝向 + 炮口火光。
//  数值仍然由各派生塔在自己的构造函数里填（KingdomRush 那套）。
// ============================================================
class Tower {
protected:
    TowerType type;
    SDL_FPoint pos;
    float damage = 0.f;
    float range = 0.f;
    float cooldown = 0.f;
    float fireRate = 1.f;        // 开火间隔（秒）
    float slowFactor = 0.5f;
    float slowDuration = 0.f;
    float damageOverTime = 0.f;
    int level = 1;
    float burDuration = 0.f;
    int cost = 0;                // 建造价
    int upgradeSpent = 0;        // 升级累计花费（出售时按总投入返还）

    TargetMode targetMode = TargetMode::First;
    float turretAngle = -1.5707963f;   // 炮口朝向（弧度，默认朝上）
    float muzzleFlash = 0.f;           // 开火闪光的剩余时间（纯视觉）

public:
    explicit Tower(TowerType type, float x, float y);
    virtual ~Tower() = default;

    virtual void update(float dt);
    virtual void act(Player& player, float dt);
    virtual std::unique_ptr<Bullet> fireBullet(SDL_FPoint dir);
    virtual void upgrade();

    Monster* findTarget(const std::vector<std::unique_ptr<Monster>>& monsters) const;

    bool canFire() const { return cooldown <= 0.f; }
    void resetCooldown() { cooldown = fireRate; }

    // getters
    const SDL_FPoint& getPos() const { return pos; }
    TowerType getType() const { return type; }
    float getDamage() const { return damage; }
    float getRange() const { return range; }
    int getLevel() const { return level; }
    float getCooldown() const { return cooldown; }
    float getFireRate() const { return fireRate; }
    float getSlowFactor() const { return slowFactor; }
    float getSlowDuration() const { return slowDuration; }
    float getDamageOverTime() const { return damageOverTime; }
    float getBurDuration() const { return burDuration; }
    int getCost() const { return cost; }
    int getInvested() const { return cost + upgradeSpent; }
    int getSellValue() const { return (int)(getInvested() * cfg::SELL_REFUND); }
    bool isMaxLevel() const { return level >= cfg::MAX_LEVEL; }
    int getUpgradeCost() const { return isMaxLevel() ? 0 : cost * level; }
    float getMuzzleFlash() const { return muzzleFlash; }
    float getTurretAngle() const { return turretAngle; }

    void cycleTargetMode();
    TargetMode getTargetMode() const { return targetMode; }
    const char* getTargetModeName() const;
};

// 塔的中文名（UI 用）
const char* towerName(TowerType type);

// 每种塔一句话简介（商店卡片/提示）
const char* towerDescription(TowerType type);
