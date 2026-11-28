#include "ArrowTower.h"
#include "TowerFactory.h"

// 箭塔：便宜、攻速快、单体。前期主力，后期靠数量补伤害
ArrowTower::ArrowTower(float x, float y) : Tower(TowerType::Arrow, x, y) {
    damage = 18.f;
    range = 135.f;
    fireRate = 0.45f;
    cost = 60;
}

static bool arrowRegistered = [] {
    TowerFactory::registerTower(TowerType::Arrow,
        [](float x, float y) { return std::make_unique<ArrowTower>(x, y); });
    return true;
}();
