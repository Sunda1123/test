#pragma once
#include "Tower.h"

// 金库：不打怪，定时产钱。前期投资、后期回本，是"贪经济还是贪防线"的取舍
class GoldTower : public Tower {
    int income_ = 15;   // 每次产多少
public:
    GoldTower(float x, float y);
    void act(Player& player, float dt) override;
    void upgrade() override;
    int getIncome() const { return income_; }
};
