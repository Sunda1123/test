#include "IceTower.h"
#include "TowerFactory.h"
#include "../Bullet/IceBullet.h"

// 冰塔：伤害很低，但减速叠层是"防线能不能撑住"的关键
IceTower::IceTower(float x, float y) : Tower(TowerType::Ice, x, y) {
    damage = 8.f;
    range = 120.f;
    fireRate = 0.6f;
    slowFactor = 0.55f;
    slowDuration = 2.2f;
    cost = 90;
}

void IceTower::upgrade() {
    Tower::upgrade();
    slowDuration += 0.35f;   // 基础升级已经乘过 1.1，这里再补一点，让冰塔越升越"冻"
}

std::unique_ptr<Bullet> IceTower::fireBullet(SDL_FPoint dir) {
    return std::make_unique<IceBullet>(pos, dir, damage, slowFactor, slowDuration);
}

static bool iceRegistered = [] {
    TowerFactory::registerTower(TowerType::Ice,
        [](float x, float y) { return std::make_unique<IceTower>(x, y); });
    return true;
}();
