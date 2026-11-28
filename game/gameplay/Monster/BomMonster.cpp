#include "BomMonster.h"
#include "MonsterFactory.h"

BomMonster::BomMonster(float x, float y) : Monster(MonsterType::BOM, x, y) {
    hp = maxHp = 75.f;
    baseSpeed = speed = 48.f;
    rewardGold = 20;
    radius = 11.f;
    color = {92, 96, 110, 255};
    leakDamage = 8;   // 漏怪=在基地脸上爆炸
}

static bool bomRegistered = [] {
    MonsterFactory::registerMonster(MonsterType::BOM, [](float x, float y) {
        return std::make_unique<BomMonster>(x, y);
    });
    return true;
}();
