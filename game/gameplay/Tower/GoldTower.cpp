#include "GoldTower.h"
#include "TowerFactory.h"
#include "../Player/Player.h"

GoldTower::GoldTower(float x, float y) : Tower(TowerType::Gold, x, y) {
    fireRate = 2.2f;
    cost = 150;
}

void GoldTower::act(Player& player, float dt) {
    update(dt);
    if (canFire()) {
        player.addGold(income_);
        resetCooldown();
        muzzleFlash = 0.25f;   // 冒个金光，提示"产钱了"
    }
}

void GoldTower::upgrade() {
    Tower::upgrade();
    income_ += 5;   // 金库升级只加产量，其他属性意义不大
}

static bool goldRegistered = [] {
    TowerFactory::registerTower(TowerType::Gold,
        [](float x, float y) { return std::make_unique<GoldTower>(x, y); });
    return true;
}();
