#include "CannonTower.h"
#include "TowerFactory.h"
#include "../Bullet/CannonBullet.h"

// 加农炮：慢、贵、单发高伤 + 范围溅射，专治成群的怪
CannonTower::CannonTower(float x, float y) : Tower(TowerType::Cannon, x, y) {
    damage = 52.f;
    range = 155.f;
    fireRate = 1.25f;
    cost = 110;
}

std::unique_ptr<Bullet> CannonTower::fireBullet(SDL_FPoint dir) {
    return std::make_unique<CannonBullet>(pos, dir, damage, 46.f, 0.6f);
}

static bool cannonRegistered = [] {
    TowerFactory::registerTower(TowerType::Cannon,
        [](float x, float y) { return std::make_unique<CannonTower>(x, y); });
    return true;
}();
