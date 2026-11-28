#include "Bullet.h"
#include "../../../engine/math/Math2D.h"

#include <algorithm>

Bullet::Bullet(SDL_FPoint pos, SDL_FPoint dir, float damage, float speed, int pierce)
    : pos(pos), dir(dir), speed(speed), damage(damage), pierceLeft(pierce) {}

bool Bullet::update(float dt, const std::vector<std::unique_ptr<Monster>>& monsters) {
    pos.x += dir.x * speed * dt;
    pos.y += dir.y * speed * dt;

    bool hitThisFrame = false;
    for (const auto& m : monsters) {
        if (!m || m->getHp() <= 0.f) continue;
        if (std::find(hitIds.begin(), hitIds.end(), m->getId()) != hitIds.end())
            continue;   // 穿透弹不重复打同一只

        float hitDist = m->getRadius() + getRadius();
        if (dist(pos, m->getPos()) > hitDist) continue;

        m->takeDamage(damage);          // 基础伤害
        onHit(m.get(), monsters);       // 派生特效（减速/灼烧/溅射）
        hitIds.push_back(m->getId());
        hitThisFrame = true;

        if (--pierceLeft <= 0) {
            lifetime = 0.f;
            return true;
        }
    }

    lifetime -= dt;
    return hitThisFrame;
}
