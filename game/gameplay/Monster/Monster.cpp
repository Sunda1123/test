#include "Monster.h"

#include <algorithm>
#include <cmath>

namespace {
int g_nextMonsterId = 1;
}

Monster::Monster(MonsterType type, float x, float y)
    : type(type), pos{x, y}, currentWaypoint(0) {
    id = g_nextMonsterId++;
}

void Monster::update(float dt, const std::vector<SDL_FPoint>& path) {
    if (hitFlash > 0.f) hitFlash = std::max(0.f, hitFlash - dt);

    // 灼烧（焦油）：每秒掉血
    if (dotTimer > 0.f) {
        takeDamage(dotDps * dt);
        dotTimer -= dt;
        if (dotTimer <= 0.f) { dotTimer = 0.f; dotDps = 0.f; }
    }

    // 减速倒计时：结束就恢复原速、清空叠层
    if (slowTimer > 0.f) {
        slowTimer -= dt;
        if (slowTimer <= 0.f) {
            slowTimer = 0.f;
            slowStacks = 0;
            speed = baseSpeed;
        }
    }

    if (currentWaypoint >= (int)path.size()) return;

    SDL_FPoint target = path[currentWaypoint];
    float dx = target.x - pos.x;
    float dy = target.y - pos.y;
    float d = std::sqrt(dx * dx + dy * dy);
    float step = speed * dt;

    if (d <= step || d < 0.0001f) {
        // 这一帧能到（或已经重合）：贴上去，目标换成下一个
        pos = target;
        ++currentWaypoint;
    } else {
        pos.x += dx / d * step;
        pos.y += dy / d * step;
        facing = {dx / d, dy / d};
    }
}

void Monster::takeDamage(float amount) {
    if (amount <= 0.f) return;
    hp -= amount;
    if (hp < 0.f) hp = 0.f;
    hitFlash = 0.12f;
}

// 冰系减速：每次命中叠一层，速度按 factor^层数 递减，最低 30%
void Monster::applySlow(float factor, float duration) {
    if (slowStacks < 4) ++slowStacks;
    slowTimer = std::max(slowTimer, duration);
    speed = baseSpeed * std::pow(std::max(0.1f, factor), (float)slowStacks);
    speed = std::max(speed, baseSpeed * 0.3f);
}

void Monster::applyDot(float dps, float duration) {
    // 刷新持续时间；DPS 取更强的那一次（不无限叠，防止焦油塔一多秒天秒地）
    dotDps = std::max(dotDps, dps);
    dotTimer = std::max(dotTimer, duration);
}

void Monster::scaleStats(float hpMul, float speedMul) {
    maxHp *= hpMul;
    hp = maxHp;
    speed = baseSpeed *= speedMul;
}
