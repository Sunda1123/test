#include "ParticleSystem.h"
#include "../render/Shape.h"

#include <algorithm>
#include <cmath>
#include <random>

namespace {
std::mt19937& rng() {
    static std::mt19937 gen{0xC0FFEEu};
    return gen;
}
float randRange(float lo, float hi) {
    std::uniform_real_distribution<float> d(lo, hi);
    return d(rng());
}
} // namespace

void ParticleSystem::burst(float x, float y, int count, SDL_Color color,
                           float speedMin, float speedMax, float lifeMin, float lifeMax,
                           float sizeMin, float sizeMax, float gravity) {
    for (int i = 0; i < count; ++i) {
        if (particles_.size() >= kMaxParticles) break;
        float a = randRange(0.f, 6.2831853f);
        float speed = randRange(speedMin, speedMax);
        Particle p;
        p.pos = {x, y};
        p.vel = {std::cos(a) * speed, std::sin(a) * speed};
        p.maxLife = p.life = randRange(lifeMin, lifeMax);
        p.size = randRange(sizeMin, sizeMax);
        p.color = color;
        p.gravity = gravity;
        p.drag = randRange(1.5f, 3.5f);
        particles_.push_back(p);
    }
}

void ParticleSystem::spray(float x, float y, int count, SDL_Color color, float angle,
                           float spread, float speedMin, float speedMax,
                           float lifeMin, float lifeMax, float sizeMin, float sizeMax,
                           float gravity) {
    for (int i = 0; i < count; ++i) {
        if (particles_.size() >= kMaxParticles) break;
        float a = angle + randRange(-spread, spread);
        float speed = randRange(speedMin, speedMax);
        Particle p;
        p.pos = {x, y};
        p.vel = {std::cos(a) * speed, std::sin(a) * speed};
        p.maxLife = p.life = randRange(lifeMin, lifeMax);
        p.size = randRange(sizeMin, sizeMax);
        p.color = color;
        p.gravity = gravity;
        p.drag = randRange(1.f, 2.5f);
        particles_.push_back(p);
    }
}

void ParticleSystem::update(float dt) {
    for (auto& p : particles_) {
        p.pos.x += p.vel.x * dt;
        p.pos.y += p.vel.y * dt;
        p.vel.y += p.gravity * dt;

        // 指数阻尼（跟帧率无关）
        float damp = std::exp(-p.drag * dt);
        p.vel.x *= damp;
        p.vel.y *= damp;
        p.life -= dt;
    }
    // 倒着换删，避免 vector 中间删除的搬移
    for (int i = (int)particles_.size() - 1; i >= 0; --i) {
        if (particles_[i].life <= 0.f) {
            particles_[i] = particles_.back();
            particles_.pop_back();
        }
    }
}

void ParticleSystem::render(SDL_Renderer* r, float offsetX, float offsetY) const {
    for (const auto& p : particles_) {
        float t = std::max(0.f, p.life / p.maxLife);   // 1 → 0
        SDL_Color c = p.color;
        c.a = (Uint8)(p.color.a * t);
        float size = p.size * (0.35f + 0.65f * t);
        shape::fillCircle(r, p.pos.x + offsetX, p.pos.y + offsetY, size, c);
    }
}

void ParticleSystem::clear() { particles_.clear(); }
