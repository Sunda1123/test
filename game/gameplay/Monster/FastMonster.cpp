#include "FastMonster.h"
#include "MonsterFactory.h"

// 快跑怪：纸糊的血，但速度是普通怪的两倍，专治"只堆伤害不堆减速"
FastMonster::FastMonster(float x, float y) : Monster(MonsterType::FAST, x, y) {
    hp = maxHp = 55.f;
    baseSpeed = speed = 105.f;
    rewardGold = 10;
    radius = 8.f;
    color = {250, 190, 60, 255};
    leakDamage = 1;
}

static bool fastRegistered = [] {
    MonsterFactory::registerMonster(MonsterType::FAST, [](float x, float y) {
        return std::make_unique<FastMonster>(x, y);
    });
    return true;
}();
