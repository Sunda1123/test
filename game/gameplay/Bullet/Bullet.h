#pragma once
#include <SDL3/SDL.h>
#include <memory>
#include <vector>

#include "../Monster/Monster.h"

// ============================================================
//  Bullet 基类（v2）
//  改动：
//   · update 返回"这一帧有没有命中"，World 拿它放火花
//   · 支持穿透（pierceLeft），魔法弹穿过两个目标
//   · onHit 拿到全部怪列表，加农炮可以做范围溅射
//   · 记录已命中的目标，穿透弹不会对同一只怪反复结算
// ============================================================
class Bullet {
public:
    Bullet(SDL_FPoint pos, SDL_FPoint dir, float damage, float speed = 380.f, int pierce = 1);
    virtual ~Bullet() = default;

    bool update(float dt, const std::vector<std::unique_ptr<Monster>>& monsters);

    bool isDead() const { return lifetime <= 0.f; }
    SDL_FPoint getPos() const { return pos; }
    SDL_FPoint getDir() const { return dir; }
    float getDamage() const { return damage; }
    virtual float getRadius() const { return 3.5f; }
    virtual SDL_Color getColor() const { return {255, 225, 90, 255}; }

    // 命中钩子：基类扣血已经做完，派生弹只加"额外效果"
    virtual void onHit(Monster* m, const std::vector<std::unique_ptr<Monster>>& all) {
        (void)m;
        (void)all;
    }

private:
    SDL_FPoint pos;
    SDL_FPoint dir;          // 单位向量
    float speed = 380.f;
    float damage = 0.f;
    float lifetime = 2.5f;
    int pierceLeft = 1;
    std::vector<int> hitIds;   // 已经打过的怪 id（穿透用；存 id 不存裸指针，怪死了也不会悬空）
};
