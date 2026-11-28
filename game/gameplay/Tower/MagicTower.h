#pragma once
#include "Tower.h"

class MagicTower : public Tower {
public:
    MagicTower(float x, float y);
    std::unique_ptr<Bullet> fireBullet(SDL_FPoint dir) override;
};
