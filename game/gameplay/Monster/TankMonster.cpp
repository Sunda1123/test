#include "TankMonster.h"
#include "MonsterFactory.h"

// 坦克：血厚、走得慢、漏了扣 3 点基地血
TankMonster::TankMonster(float x, float y) : Monster(MonsterType::TANK, x, y) {
    hp = maxHp = 300.f;
    baseSpeed = speed = 36.f;
    rewardGold = 35;
    radius = 14.f;
    color = {150, 105, 75, 255};
    leakDamage = 3;
}

static bool tankRegistered = [] {
    MonsterFactory::registerMonster(MonsterType::TANK, [](float x, float y) {
        return std::make_unique<TankMonster>(x, y);
    });
    return true;
}();
