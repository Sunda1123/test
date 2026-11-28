#include "BossMonster.h"
#include "MonsterFactory.h"

BossMonster::BossMonster(float x, float y) : Monster(MonsterType::BOSS, x, y) {
    hp = maxHp = 2600.f;
    baseSpeed = speed = 30.f;
    rewardGold = 300;
    radius = 22.f;
    color = {205, 45, 70, 255};
    leakDamage = 20;
}

static bool bossRegistered = [] {
    MonsterFactory::registerMonster(MonsterType::BOSS, [](float x, float y) {
        return std::make_unique<BossMonster>(x, y);
    });
    return true;
}();
