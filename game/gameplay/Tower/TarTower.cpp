#include "TarTower.h"
#include "TowerFactory.h"
#include "../Bullet/TarBullet.h"

// 焦油塔：自身不造成撞击伤害，命中后挂持续灼烧，越肉的怪越怕它
TarTower::TarTower(float x, float y) : Tower(TowerType::Tar, x, y) {
    damage = 0.f;
    range = 110.f;
    fireRate = 1.6f;
    damageOverTime = 12.f;
    burDuration = 4.f;
    cost = 120;
}

std::unique_ptr<Bullet> TarTower::fireBullet(SDL_FPoint dir) {
    return std::make_unique<TarBullet>(pos, dir, damage, damageOverTime, burDuration);
}

static bool tarRegistered = [] {
    TowerFactory::registerTower(TowerType::Tar,
        [](float x, float y) { return std::make_unique<TarTower>(x, y); });
    return true;
}();
