#pragma once
#include "Monster.h"

// BOSS：最后一波的大家伙，血厚、走得慢、漏了直接扣 20 点基地血
class BossMonster : public Monster {
public:
    BossMonster(float x, float y);
};
