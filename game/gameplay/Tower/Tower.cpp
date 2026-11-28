#include "Tower.h"
#include "../Player/Player.h"
#include "../Bullet/Bullet.h"
#include "../../../engine/math/Math2D.h"

#include <algorithm>
#include <cmath>

Tower::Tower(TowerType type, float x, float y) : type(type), pos{x, y} {}

Monster* Tower::findTarget(const std::vector<std::unique_ptr<Monster>>& monsters) const {
    Monster* best = nullptr;
    float bestScore = -1e30f;
    float rangeSq = range * range;

    for (const auto& m : monsters) {
        if (!m || m->getHp() <= 0.f) continue;

        float dx = m->getPos().x - pos.x;
        float dy = m->getPos().y - pos.y;
        float d2 = dx * dx + dy * dy;
        if (d2 > rangeSq) continue;

        float score = 0.f;
        switch (targetMode) {
            case TargetMode::First:
                // 路点走得越远越优先；同一路点里选离塔近的（更快打中）
                score = m->getProgress() * 100000.f - d2;
                break;
            case TargetMode::Strongest:
                score = m->getHp();
                break;
            case TargetMode::Nearest:
                score = -d2;
                break;
        }
        if (score > bestScore) {
            bestScore = score;
            best = m.get();
        }
    }
    return best;
}

void Tower::update(float dt) {
    if (cooldown > 0.f) cooldown -= dt;
    if (muzzleFlash > 0.f) muzzleFlash = std::max(0.f, muzzleFlash - dt);
}

void Tower::act(Player& player, float dt) {
    update(dt);
    if (!canFire()) return;

    Monster* target = findTarget(player.monsters);
    if (!target) return;

    SDL_FPoint d{target->getPos().x - pos.x, target->getPos().y - pos.y};
    turretAngle = std::atan2(d.y, d.x);

    auto bullet = fireBullet(normalize(d));
    if (bullet) player.bullets.push_back(std::move(bullet));

    resetCooldown();
    muzzleFlash = 0.09f;
}

std::unique_ptr<Bullet> Tower::fireBullet(SDL_FPoint dir) {
    return std::make_unique<Bullet>(pos, dir, damage);
}

void Tower::upgrade() {
    if (isMaxLevel()) return;

    upgradeSpent += getUpgradeCost();   // 先按"当前等级"记账，再升级
    ++level;

    damage *= 1.25f;
    range *= 1.06f;
    fireRate = std::max(0.18f, fireRate * 0.92f);   // 间隔变短 = 攻速变快
    damageOverTime *= 1.2f;
    burDuration *= 1.1f;
    slowFactor = std::max(0.2f, slowFactor * 0.94f);
    slowDuration *= 1.1f;
}

void Tower::cycleTargetMode() {
    switch (targetMode) {
        case TargetMode::First:     targetMode = TargetMode::Strongest; break;
        case TargetMode::Strongest: targetMode = TargetMode::Nearest;   break;
        case TargetMode::Nearest:   targetMode = TargetMode::First;     break;
    }
}

const char* Tower::getTargetModeName() const {
    switch (targetMode) {
        case TargetMode::First:     return "最前";
        case TargetMode::Strongest: return "最强";
        case TargetMode::Nearest:   return "最近";
    }
    return "最前";
}

const char* towerName(TowerType type) {
    switch (type) {
        case TowerType::Arrow:  return "箭塔";
        case TowerType::Cannon: return "加农炮";
        case TowerType::Magic:  return "魔法塔";
        case TowerType::Ice:    return "冰塔";
        case TowerType::Tar:    return "焦油塔";
        case TowerType::Gold:   return "金库";
    }
    return "塔";
}

const char* towerDescription(TowerType type) {
    switch (type) {
        case TowerType::Arrow:  return "攻速快，单体";
        case TowerType::Cannon: return "范围溅射";
        case TowerType::Magic:  return "穿透两个目标";
        case TowerType::Ice:    return "减速叠层";
        case TowerType::Tar:    return "持续灼烧";
        case TowerType::Gold:   return "定期产金币";
    }
    return "";
}
