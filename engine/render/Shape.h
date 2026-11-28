#pragma once
#include <SDL3/SDL.h>
#include <algorithm>
#include <cmath>
#include <vector>

// ============================================================
//  Shape.h —— engine 层的小画笔（header-only）
//  项目里以前全是 SDL_RenderFillRect，塔/怪/子弹只能画方块。
//  这里补一批"无状态纯函数"：圆、环、虚线圆、三角形、圆角矩形、颜色混合。
//  约定：全部用【逻辑坐标】，颜色统一 SDL_Color（含 alpha）。
//  ⚠️ 只放"画一下就走"的函数；有状态的（粒子、动画）另开文件。
// ============================================================

namespace shape {

inline SDL_Color withAlpha(SDL_Color c, Uint8 a) {
    return SDL_Color{c.r, c.g, c.b, a};
}

// SDL3 的 SDL_Vertex 用浮点颜色（SDL_FColor），这里统一转一下
inline SDL_FColor toFColor(SDL_Color c) {
    return SDL_FColor{c.r / 255.f, c.g / 255.f, c.b / 255.f, c.a / 255.f};
}

// 线性混色：t=0 取 a，t=1 取 b（给"受击白闪/血条渐变"用）
inline SDL_Color mix(SDL_Color a, SDL_Color b, float t) {
    if (t < 0.f) t = 0.f;
    if (t > 1.f) t = 1.f;
    return SDL_Color{
        (Uint8)(a.r + (b.r - a.r) * t),
        (Uint8)(a.g + (b.g - a.g) * t),
        (Uint8)(a.b + (b.b - a.b) * t),
        (Uint8)(a.a + (b.a - a.a) * t)};
}

// 变亮/变暗（amount>0 加白，<0 加黑）
inline SDL_Color shade(SDL_Color c, float amount) {
    SDL_Color target = amount >= 0 ? SDL_Color{255, 255, 255, c.a} : SDL_Color{0, 0, 0, c.a};
    return mix(c, target, amount >= 0 ? amount : -amount);
}

inline void fillRect(SDL_Renderer* r, float x, float y, float w, float h, SDL_Color c) {
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(r, c.r, c.g, c.b, c.a);
    SDL_FRect rect{x, y, w, h};
    SDL_RenderFillRect(r, &rect);
}

inline void outlineRect(SDL_Renderer* r, float x, float y, float w, float h, SDL_Color c,
                        float thickness = 1.f) {
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(r, c.r, c.g, c.b, c.a);
    SDL_FRect rect{x, y, w, h};
    for (int i = 0; i < (int)thickness; ++i) {
        SDL_FRect rr{rect.x + i, rect.y + i, rect.w - 2 * i, rect.h - 2 * i};
        SDL_RenderRect(r, &rr);
    }
}

inline void line(SDL_Renderer* r, float x1, float y1, float x2, float y2, SDL_Color c) {
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(r, c.r, c.g, c.b, c.a);
    SDL_RenderLine(r, x1, y1, x2, y2);
}

// 实心圆：按扫描线一横条一横条填（SDL3 没有现成 FillCircle）
inline void fillCircle(SDL_Renderer* r, float cx, float cy, float radius, SDL_Color c) {
    if (radius <= 0.f) return;
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(r, c.r, c.g, c.b, c.a);
    int ir = (int)std::ceil(radius);
    for (int dy = -ir; dy <= ir; ++dy) {
        float w = std::sqrt(std::max(0.f, radius * radius - (float)(dy * dy)));
        if (w <= 0.f) continue;
        SDL_FRect span{cx - w, cy + (float)dy, w * 2.f, 1.f};
        SDL_RenderFillRect(r, &span);
    }
}

// 圆环（描边），segments 越大越圆
inline void circleOutline(SDL_Renderer* r, float cx, float cy, float radius, SDL_Color c,
                          int segments = 48) {
    if (segments < 3) segments = 3;
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(r, c.r, c.g, c.b, c.a);
    float px = cx + radius, py = cy;
    for (int i = 1; i <= segments; ++i) {
        float a = (float)i / segments * 6.28318530718f;
        float nx = cx + std::cos(a) * radius;
        float ny = cy + std::sin(a) * radius;
        SDL_RenderLine(r, px, py, nx, ny);
        px = nx;
        py = ny;
    }
}

// 虚线圈：射程指示用它，比实线"轻"很多，不挡视野
inline void dashedCircle(SDL_Renderer* r, float cx, float cy, float radius, SDL_Color c,
                         int dashes = 36, float duty = 0.55f) {
    if (dashes < 3) dashes = 3;
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(r, c.r, c.g, c.b, c.a);
    for (int i = 0; i < dashes; ++i) {
        if (i % 2) continue;
        float a0 = (float)i / dashes * 6.28318530718f;
        float a1 = a0 + 6.28318530718f / dashes * duty;
        SDL_RenderLine(r, cx + std::cos(a0) * radius, cy + std::sin(a0) * radius,
                       cx + std::cos(a1) * radius, cy + std::sin(a1) * radius);
    }
}

// 实心三角形（用 SDL_RenderGeometry 一次提交，适合做箭头/塔尖）
inline void fillTriangle(SDL_Renderer* r, float x1, float y1, float x2, float y2,
                         float x3, float y3, SDL_Color c) {
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    SDL_Vertex v[3];
    SDL_FColor fc = toFColor(c);
    for (int i = 0; i < 3; ++i) v[i].color = fc;
    v[0].position = {x1, y1};
    v[1].position = {x2, y2};
    v[2].position = {x3, y3};
    SDL_RenderGeometry(r, nullptr, v, 3, nullptr, 0);
}

// 圆角矩形：四角圆弧拆成三角扇再提交。面板/按钮用它，比直角柔和
inline void fillRoundRect(SDL_Renderer* r, float x, float y, float w, float h, float radius,
                          SDL_Color c, int cornerSteps = 5) {
    if (radius <= 0.f) { fillRect(r, x, y, w, h, c); return; }
    radius = std::min(radius, std::min(w, h) * 0.5f);

    // 周长上的点：从左上角开始顺时针绕一圈
    std::vector<SDL_FPoint> pts;
    const float centersX[4] = {x + radius, x + w - radius, x + w - radius, x + radius};
    const float centersY[4] = {y + radius, y + radius, y + h - radius, y + h - radius};
    const float startA[4] = {3.14159265f, -1.5707963f, 0.f, 1.5707963f};
    for (int corner = 0; corner < 4; ++corner) {
        for (int i = 0; i <= cornerSteps; ++i) {
            float a = startA[corner] + (1.5707963f * (float)i / cornerSteps);
            pts.push_back({centersX[corner] + std::cos(a) * radius,
                           centersY[corner] + std::sin(a) * radius});
        }
    }

    // 以中心点做扇形三角形
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    SDL_FPoint center{x + w * 0.5f, y + h * 0.5f};
    std::vector<SDL_Vertex> verts;
    verts.reserve(pts.size() * 3);
    SDL_FColor fc = toFColor(c);
    for (size_t i = 0; i < pts.size(); ++i) {
        const SDL_FPoint& p0 = pts[i];
        const SDL_FPoint& p1 = pts[(i + 1) % pts.size()];
        SDL_Vertex a{}, b{}, cc{};
        a.position = center; a.color = fc;
        b.position = p0;     b.color = fc;
        cc.position = p1;    cc.color = fc;
        verts.push_back(a);
        verts.push_back(b);
        verts.push_back(cc);
    }
    SDL_RenderGeometry(r, nullptr, verts.data(), (int)verts.size(), nullptr, 0);
}

inline void roundRectOutline(SDL_Renderer* r, float x, float y, float w, float h, float radius,
                             SDL_Color c, float thickness = 1.f) {
    // 简化：先画外圆角，再用背景色盖内圆角不是好办法 → 用四段直边 + 四段圆弧描边
    radius = std::min(radius, std::min(w, h) * 0.5f);
    if (radius <= 0.f) { outlineRect(r, x, y, w, h, c, thickness); return; }
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(r, c.r, c.g, c.b, c.a);
    for (int i = 0; i < (int)thickness; ++i) {
        float o = (float)i;
        SDL_RenderLine(r, x + radius, y + o, x + w - radius, y + o);
        SDL_RenderLine(r, x + radius, y + h - o, x + w - radius, y + h - o);
        SDL_RenderLine(r, x + o, y + radius, x + o, y + h - radius);
        SDL_RenderLine(r, x + w - o, y + radius, x + w - o, y + h - radius);
        for (int cIdx = 0; cIdx < 4; ++cIdx) {
            float cx = (cIdx == 0 || cIdx == 3) ? x + radius : x + w - radius;
            float cy = (cIdx < 2) ? y + radius : y + h - radius;
            float a0 = (cIdx == 0) ? 3.14159265f : (cIdx == 1) ? -1.5707963f
                     : (cIdx == 2) ? 0.f : 1.5707963f;
            const int seg = 8;
            float px = cx + std::cos(a0) * radius;
            float py = cy + std::sin(a0) * radius;
            for (int s = 1; s <= seg; ++s) {
                float a = a0 + 1.5707963f * (float)s / seg;
                float nx = cx + std::cos(a) * radius;
                float ny = cy + std::sin(a) * radius;
                SDL_RenderLine(r, px, py, nx, ny);
                px = nx; py = ny;
            }
        }
    }
}

// 朝向某角度的三角形（箭头/炮管/锥体），angle 单位弧度
inline void fillArrow(SDL_Renderer* r, float x, float y, float angle, float len, float width,
                      SDL_Color c) {
    float ux = std::cos(angle), uy = std::sin(angle);
    float px = -uy, py = ux;
    float tipX = x + ux * len, tipY = y + uy * len;
    float baseX = x - ux * len * 0.25f, baseY = y - uy * len * 0.25f;
    fillTriangle(r, tipX, tipY,
                 baseX + px * width, baseY + py * width,
                 baseX - px * width, baseY - py * width, c);
}

} // namespace shape
