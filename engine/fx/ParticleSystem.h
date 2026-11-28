#pragma once
#include <SDL3/SDL.h>
#include <vector>

// ============================================================
//  ParticleSystem —— engine 层通用粒子（爆点/火花/烟雾）
//  只做最基础的一档：位置 + 速度 + 重力 + 阻力 + 寿命 + 颜色/大小。
//  够用就行，真要做曲线/贴图粒子再另开模块。
// ============================================================
struct Particle {
    SDL_FPoint pos{0, 0};
    SDL_FPoint vel{0, 0};
    float life = 1.f;
    float maxLife = 1.f;
    float size = 3.f;
    float gravity = 0.f;
    float drag = 2.f;
    SDL_Color color{255, 255, 255, 255};
};

class ParticleSystem {
public:
    // 向四周爆开 count 个粒子
    void burst(float x, float y, int count, SDL_Color color,
               float speedMin, float speedMax, float lifeMin, float lifeMax,
               float sizeMin = 2.f, float sizeMax = 5.f, float gravity = 0.f);

    // 朝某个方向喷（炮口火焰/拖尾）
    void spray(float x, float y, int count, SDL_Color color, float angle, float spread,
               float speedMin, float speedMax, float lifeMin, float lifeMax,
               float sizeMin, float sizeMax, float gravity = 0.f);

    void update(float dt);
    void render(SDL_Renderer* r, float offsetX = 0.f, float offsetY = 0.f) const;
    void clear();
    size_t count() const { return particles_.size(); }

private:
    std::vector<Particle> particles_;
    static constexpr size_t kMaxParticles = 1200;
};
