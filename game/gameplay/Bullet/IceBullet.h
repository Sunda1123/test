#pragma once
#include "Bullet.h"

// 冰弹：命中额外挂减速（叠层，越打越慢）
class IceBullet : public Bullet {
    float slowFactor;
    float slowDuration;
public:
    IceBullet(SDL_FPoint pos, SDL_FPoint dir, float damage,
              float slowFactor, float slowDuration, float speed = 420.f)
        : Bullet(pos, dir, damage, speed),
          slowFactor(slowFactor), slowDuration(slowDuration) {}

    SDL_Color getColor() const override { return {120, 220, 255, 255}; }
    float getRadius() const override { return 4.f; }

protected:
    void onHit(Monster* m, const std::vector<std::unique_ptr<Monster>>&) override {
        m->applySlow(slowFactor, slowDuration);
    }
};
