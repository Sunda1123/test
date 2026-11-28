#pragma once
#include "Tower.h"

class CannonTower : public Tower {
public:
    CannonTower(float x, float y);
    std::unique_ptr<Bullet> fireBullet(SDL_FPoint dir) override;
};
