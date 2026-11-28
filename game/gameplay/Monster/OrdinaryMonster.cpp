#include "OrdinaryMonster.h"
#include "MonsterFactory.h"

// 普通怪：没有花活，血/速均衡，靠数量压人
OrdinaryMonster::OrdinaryMonster(float x, float y) : Monster(MonsterType::ORDINARY, x, y) {
    hp = maxHp = 90.f;
    baseSpeed = speed = 55.f;
    rewardGold = 12;
    radius = 10.f;
    color = {226, 88, 74, 255};
    leakDamage = 1;
}

static bool ordinaryRegistered = [] {
    MonsterFactory::registerMonster(MonsterType::ORDINARY, [](float x, float y) {
        return std::make_unique<OrdinaryMonster>(x, y);
    });
    return true;
}();
