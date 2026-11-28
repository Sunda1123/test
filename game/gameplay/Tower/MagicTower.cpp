#include "MagicTower.h"
#include "TowerFactory.h"
#include "../Bullet/MagicBullet.h"

// 魔法塔：射程最远，子弹能穿透两个目标，适合放在长直道尽头
MagicTower::MagicTower(float x, float y) : Tower(TowerType::Magic, x, y) {
    damage = 30.f;
    range = 170.f;
    fireRate = 0.8f;
    cost = 140;
}

std::unique_ptr<Bullet> MagicTower::fireBullet(SDL_FPoint dir) {
    return std::make_unique<MagicBullet>(pos, dir, damage);
}

static bool magicRegistered = [] {
    TowerFactory::registerTower(TowerType::Magic,
        [](float x, float y) { return std::make_unique<MagicTower>(x, y); });
    return true;
}();
