#pragma once
#include "Monster.h"

// 分裂怪：死亡时裂成两只小分裂怪（小怪不再分裂）
class SplitMonster : public Monster {
    bool child_ = false;   // 是分裂出来的小怪吗（小怪不再分裂，防无限套娃）
public:
    explicit SplitMonster(float x, float y, bool child = false);
    void onDeath(std::vector<std::unique_ptr<Monster>>& reinforcements) override;
};
