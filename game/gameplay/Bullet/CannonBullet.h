#pragma once
#include "Bullet.h"
#include "../../../engine/math/Math2D.h"

// 炮弹：命中后以命中点为中心做范围溅射
class CannonBullet : public Bullet {
    float splashRadius;
    float splashRatio;   // 溅射伤害 = 主伤害 × 这个比例
public:
    CannonBullet(SDL_FPoint pos, SDL_FPoint dir, float damage,
                 float splashRadius, float splashRatio = 0.6f, float speed = 330.f)
        : Bullet(pos, dir, damage, speed),
          splashRadius(splashRadius), splashRatio(splashRatio) {}

    SDL_Color getColor() const override { return {255, 150, 60, 255}; }
    float getRadius() const override { return 5.5f; }

protected:
    void onHit(Monster* primary, const std::vector<std::unique_ptr<Monster>>& all) override {
        SDL_FPoint center = primary->getPos();
        for (const auto& m : all) {
            if (!m || m.get() == primary || m->getHp() <= 0.f) continue;
            if (dist(center, m->getPos()) <= splashRadius + m->getRadius())
                m->takeDamage(getDamage() * splashRatio);
        }
    }
};
