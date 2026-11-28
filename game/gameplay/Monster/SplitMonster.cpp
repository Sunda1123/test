#include "SplitMonster.h"
#include "MonsterFactory.h"

SplitMonster::SplitMonster(float x, float y, bool child)
    : Monster(MonsterType::SPLIT, x, y), child_(child) {
    if (child_) {
        hp = maxHp = 28.f;
        baseSpeed = speed = 88.f;
        rewardGold = 4;
        radius = 7.f;
        color = {196, 130, 230, 255};
        leakDamage = 1;
    } else {
        hp = maxHp = 80.f;
        baseSpeed = speed = 62.f;
        rewardGold = 18;
        radius = 11.f;
        color = {168, 88, 214, 255};
        leakDamage = 1;
    }
}

void SplitMonster::onDeath(std::vector<std::unique_ptr<Monster>>& reinforcements) {
    if (child_) return;   // 小怪死了就真死了

    // 在尸体左右各生一只，继承"走到第几个路点"，这样它们接着往前走
    for (int i = 0; i < 2; ++i) {
        auto baby = std::make_unique<SplitMonster>(pos.x + (i == 0 ? -10.f : 10.f),
                                                   pos.y + (i == 0 ? -6.f : 6.f), true);
        baby->setWaypoint(currentWaypoint);
        reinforcements.push_back(std::move(baby));
    }
}

static bool splitRegistered = [] {
    MonsterFactory::registerMonster(MonsterType::SPLIT, [](float x, float y) {
        return std::make_unique<SplitMonster>(x, y);
    });
    return true;
}();
