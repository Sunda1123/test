#pragma once
#include "Monster.h"

// 自爆怪：本身不难打，但一旦漏到基地就是 8 点伤害 —— 优先级很高
class BomMonster : public Monster {
public:
    BomMonster(float x, float y);
};
