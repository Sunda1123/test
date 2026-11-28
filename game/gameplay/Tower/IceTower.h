#pragma once
#include "Tower.h"

class IceTower : public Tower {
public:
    IceTower(float x, float y);
    std::unique_ptr<Bullet> fireBullet(SDL_FPoint dir) override;
    void upgrade() override;   // 冰塔升级额外延长冰冻时间（招牌效果）
};
