#include "PoisonMonster.h"
#include "MonsterFactory.h"

PoisonMonster::PoisonMonster(float x, float y) : Monster(MonsterType::POISON, x, y) {
    hp = maxHp = 90.f;
    baseSpeed = speed = 58.f;
    rewardGold = 16;
    radius = 10.f;
    color = {112, 200, 92, 255};
    leakDamage = 1;
    leakPoisonDps = 3.f;
    leakPoisonTime = 5.f;
}

static bool poisonRegistered = [] {
    MonsterFactory::registerMonster(MonsterType::POISON, [](float x, float y) {
        return std::make_unique<PoisonMonster>(x, y);
    });
    return true;
}();
