#pragma once
#include "Bullet.h"

// 魔法弹：能穿过两个目标（pierce=2），单发伤害介于箭和炮之间
class MagicBullet : public Bullet {
public:
    MagicBullet(SDL_FPoint pos, SDL_FPoint dir, float damage, float speed = 520.f)
        : Bullet(pos, dir, damage, speed, 2) {}

    SDL_Color getColor() const override { return {220, 120, 255, 255}; }
    float getRadius() const override { return 5.f; }
};
