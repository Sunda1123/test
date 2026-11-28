#pragma once
#include "Bullet.h"

// 焦油弹：命中挂持续灼烧（每秒掉血）
class TarBullet : public Bullet {
    float dotDps;
    float dotDuration;
public:
    TarBullet(SDL_FPoint pos, SDL_FPoint dir, float damage,
              float dotDps, float dotDuration, float speed = 300.f)
        : Bullet(pos, dir, damage, speed),
          dotDps(dotDps), dotDuration(dotDuration) {}

    SDL_Color getColor() const override { return {120, 200, 80, 255}; }
    float getRadius() const override { return 5.f; }

protected:
    void onHit(Monster* m, const std::vector<std::unique_ptr<Monster>>&) override {
        m->applyDot(dotDps, dotDuration);
    }
};
