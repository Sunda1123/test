#pragma once
#include "Monster.h"

// 毒怪：漏到基地会给基地挂 5 秒持续毒伤（3 点/秒）
class PoisonMonster : public Monster {
public:
    PoisonMonster(float x, float y);
};
