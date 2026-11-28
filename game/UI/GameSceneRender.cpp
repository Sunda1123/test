#include "GameScene.h"

#include "../../engine/GameApp.h"
#include "../../engine/UI/HealthBar.h"
#include "../../engine/UI/TextRenderer.h"
#include "../../engine/math/Math2D.h"
#include "../../engine/render/Shape.h"
#include "../gameplay/GameConfig.h"
#include "../gameplay/GameData.h"
#include "../gameplay/GameSession.h"
#include "../gameplay/Monster/MonsterFactory.h"
#include "../gameplay/Tower/TowerFactory.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

namespace {

SDL_Color panelBg() { return SDL_Color{24, 27, 38, 235}; }
SDL_Color panelBorder() { return SDL_Color{62, 70, 92, 255}; }
SDL_Color accent() { return SDL_Color{255, 196, 80, 255}; }
SDL_Color muted() { return SDL_Color{150, 158, 178, 255}; }

SDL_Color towerColor(TowerType type) {
    switch (type) {
        case TowerType::Arrow:  return {92, 186, 120, 255};
        case TowerType::Cannon: return {150, 160, 178, 255};
        case TowerType::Magic:  return {176, 116, 240, 255};
        case TowerType::Ice:    return {96, 198, 235, 255};
        case TowerType::Tar:    return {112, 150, 78, 255};
        case TowerType::Gold:   return {245, 202, 84, 255};
    }
    return {200, 200, 200, 255};
}

void textRight(SDL_Renderer* r, const std::string& text, float rightX, float y, int size,
               SDL_Color c) {
    int w = 0, h = 0;
    measureText(text, size, &w, &h);
    drawTextAt(r, text, (int)(rightX - w), (int)y, size, c.r, c.g, c.b);
}

void coinIcon(SDL_Renderer* r, float x, float y, float radius) {
    shape::fillCircle(r, x, y, radius, {245, 196, 60, 255});
    shape::circleOutline(r, x, y, radius, {140, 100, 20, 255}, 20);
    drawTextCentered(r, "¥", x, y - radius * 0.72f, (int)(radius * 1.35f), 120, 84, 10);
}

// 塔的"图标"部分（不含底座/选中圈），卡片和地图上的塔共用
void drawTowerGlyph(SDL_Renderer* r, TowerType type, float x, float y, float s, float angle,
                    float flash, float time) {
    SDL_Color c = towerColor(type);

    switch (type) {
        case TowerType::Arrow: {
            shape::fillCircle(r, x, y, 13.f * s, shape::shade(c, -0.35f));
            shape::fillCircle(r, x, y, 9.f * s, c);
            float tipX = x + std::cos(angle) * 17.f * s;
            float tipY = y + std::sin(angle) * 17.f * s;
            float bx = x + std::cos(angle) * 2.f * s;
            float by = y + std::sin(angle) * 2.f * s;
            float px = -std::sin(angle) * 5.f * s;
            float py = std::cos(angle) * 5.f * s;
            shape::fillTriangle(r, tipX, tipY, bx + px, by + py, bx - px, by - py,
                                {236, 248, 236, 255});
            break;
        }

        case TowerType::Cannon: {
            shape::fillCircle(r, x, y, 14.f * s, {92, 98, 112, 255});
            shape::fillCircle(r, x, y, 10.f * s, c);
            shape::fillArrow(r, x, y, angle, 26.f * s, 7.f * s, {78, 82, 94, 255});
            shape::fillCircle(r, x + std::cos(angle) * 20.f * s,
                              y + std::sin(angle) * 20.f * s, 4.f * s,
                              {70, 74, 86, 255});
            break;
        }

        case TowerType::Magic: {
            float d = 16.f * s;
            shape::fillTriangle(r, x, y - d, x + d * 0.8f, y, x, y + d, shape::shade(c, -0.25f));
            shape::fillTriangle(r, x, y - d, x - d * 0.8f, y, x, y + d, c);
            shape::fillCircle(r, x, y, 5.f * s, {245, 225, 255, 255});
            float a = time * 2.4f;
            shape::fillCircle(r, x + std::cos(a) * 12.f * s, y + std::sin(a) * 12.f * s,
                              2.2f * s, {255, 240, 255, 220});
            break;
        }

        case TowerType::Ice: {
            float rr = 14.f * s;
            SDL_FPoint pts[6];
            for (int i = 0; i < 6; ++i) {
                float a = -1.5707963f + i * 1.0471976f;
                pts[i] = {x + std::cos(a) * rr, y + std::sin(a) * rr};
            }
            for (int i = 0; i < 6; ++i) {
                shape::fillTriangle(r, x, y, pts[i].x, pts[i].y,
                                    pts[(i + 1) % 6].x, pts[(i + 1) % 6].y, c);
            }
            for (int i = 0; i < 3; ++i) {
                float a = i * 1.0471976f + time * 0.6f;
                shape::line(r, x - std::cos(a) * rr * 0.8f, y - std::sin(a) * rr * 0.8f,
                            x + std::cos(a) * rr * 0.8f, y + std::sin(a) * rr * 0.8f,
                            {225, 252, 255, 220});
            }
            shape::fillCircle(r, x, y, 3.5f * s, {240, 255, 255, 255});
            break;
        }

        case TowerType::Tar: {
            shape::fillCircle(r, x, y, 14.f * s, {48, 58, 40, 255});
            shape::fillCircle(r, x, y, 11.f * s, c);
            for (int i = 0; i < 3; ++i) {
                float a = time * 1.2f + i * 2.1f;
                float rr = 4.f + 2.f * std::sin(time * 3.f + i);
                shape::fillCircle(r, x + std::cos(a) * rr, y + std::sin(a) * rr,
                                  2.2f * s, {190, 220, 120, 220});
            }
            break;
        }

        case TowerType::Gold: {
            shape::fillCircle(r, x, y, 14.f * s, c);
            shape::circleOutline(r, x, y, 14.f * s, {150, 108, 20, 255}, 24);
            shape::fillCircle(r, x, y, 10.f * s, {255, 226, 120, 255});
            drawTextCentered(r, "¥", x, y - 8.f * s, (int)(16.f * s), 120, 84, 10);
            if (flash > 0.f) {
                shape::circleOutline(r, x, y, 20.f * s + 6.f * (1.f - flash / 0.25f),
                                     {255, 240, 170, (Uint8)(flash / 0.25f * 200.f)}, 28);
            }
            break;
        }
    }

    // 炮口火光
    if (flash > 0.f && type != TowerType::Gold) {
        float a = std::min(1.f, flash / 0.09f);
        float mx = x + std::cos(angle) * 24.f * s;
        float my = y + std::sin(angle) * 24.f * s;
        shape::fillCircle(r, mx, my, 8.f * s * a, {255, 220, 120, (Uint8)(180 * a)});
        shape::fillCircle(r, mx, my, 4.f * s * a, {255, 250, 220, (Uint8)(220 * a)});
    }
}

} // namespace

// ============================================================
//  总入口
// ============================================================
void GameScene::render(SDL_Renderer* renderer) {
    SDL_SetRenderDrawColor(renderer, 13, 15, 22, 255);
    SDL_RenderClear(renderer);

    float sx = 0.f, sy = 0.f;
    if (shakeTime > 0.f) {
        float k = std::min(1.f, shakeTime / 0.38f) * shakeMag;
        sx = std::sin(playTime * 97.f) * k;
        sy = std::cos(playTime * 83.f) * k;
    }

    drawWorldLayer(renderer, sx, sy);
    drawTopBar(renderer);
    drawSidePanel(renderer);
    drawInspector(renderer);
    drawBannerAndToast(renderer);

    if (paused) drawPauseOverlay(renderer);

    if (settings().showFps && app_) {
        char buf[32];
        std::snprintf(buf, sizeof(buf), "FPS %.0f", app_->getFps());
        drawTextAt(renderer, buf, 782, 46, 10, 130, 140, 165);
    }

    SDL_RenderPresent(renderer);
}

void GameScene::drawWorldLayer(SDL_Renderer* r, float sx, float sy) {
    float ox = kMapX + sx;
    float oy = kMapY + sy;

    world.map.render(r, ox, oy);
    drawMapDecor(r, ox, oy);

    for (int i = 0; i < (int)world.player.towers.size(); ++i) {
        drawTower(r, *world.player.towers[(size_t)i], ox, oy, i == selectedIndex);
    }
    for (const auto& m : world.player.monsters) drawMonster(r, *m, ox, oy);
    for (const auto& b : world.player.bullets) drawBullet(r, *b, ox, oy);

    drawPlacementGhost(r, ox, oy);
    particles.render(r, ox, oy);
    drawFloaters(r, ox, oy);
}

// ============================================================
//  地图装饰：路径箭头 / 出生传送门 / 基地
// ============================================================
void GameScene::drawMapDecor(SDL_Renderer* r, float ox, float oy) {
    const auto& path = world.map.getPath();
    if (path.size() < 2) return;

    // 1. 路径上流动的小箭头（提示"怪往这边走"）
    for (size_t i = 1; i < path.size(); ++i) {
        SDL_FPoint a = path[i - 1], b = path[i];
        float dx = b.x - a.x, dy = b.y - a.y;
        float len = std::sqrt(dx * dx + dy * dy);
        if (len < 1.f) continue;
        float ang = std::atan2(dy, dx);
        float spacing = 40.f;
        float phase = std::fmod(playTime * 26.f, spacing);
        for (float d = phase; d < len; d += spacing) {
            float t = d / len;
            float x = a.x + dx * t + ox;
            float y = a.y + dy * t + oy;
            float px = -std::sin(ang) * 6.f;
            float py = std::cos(ang) * 6.f;
            float backX = x - std::cos(ang) * 5.f;
            float backY = y - std::sin(ang) * 5.f;
            float tipX = x + std::cos(ang) * 4.f;
            float tipY = y + std::sin(ang) * 4.f;
            shape::line(r, backX + px, backY + py, tipX, tipY, {115, 140, 185, 130});
            shape::line(r, backX - px, backY - py, tipX, tipY, {115, 140, 185, 130});
        }
    }

    // 2. 出生点：脉动红圈
    SDL_FPoint sp = path.front();
    float pulse = 0.5f + 0.5f * std::sin(playTime * 3.4f);
    shape::circleOutline(r, sp.x + ox, sp.y + oy, 20.f + pulse * 6.f,
                         {255, 90, 90, (Uint8)(120 + pulse * 70)}, 32);
    shape::fillCircle(r, sp.x + ox, sp.y + oy, 7.f, {255, 120, 120, 210});
    drawTextCentered(r, "出生点", sp.x + ox, sp.y + oy - 38.f, 11, 255, 140, 130, 210);

    // 3. 基地：小城堡 + 受击红圈
    SDL_FPoint bp = path.back();
    float bx = bp.x + ox, by = bp.y + oy;
    shape::fillRoundRect(r, bx - 19, by - 12, 38, 30, 5, {32, 92, 124, 255});
    for (int i = 0; i < 4; ++i) {
        shape::fillRect(r, bx - 18 + i * 9, by - 18, 7, 8, {44, 122, 158, 255});
    }
    shape::roundRectOutline(r, bx - 19, by - 12, 38, 30, 5, {140, 220, 255, 200}, 1.f);
    shape::fillRect(r, bx - 4, by + 4, 8, 14, {16, 40, 54, 255});
    shape::circleOutline(r, bx, by - 2, 7.f, {170, 240, 255, 180}, 24);
    drawTextCentered(r, "基地", bx, by - 36, 11, 150, 230, 255, 220);

    if (baseFlash > 0.f) {
        float a = std::min(1.f, baseFlash / 0.65f);
        shape::fillCircle(r, bx, by, 34.f, {255, 60, 60, (Uint8)(80 * a)});
        shape::circleOutline(r, bx, by, 34.f, {255, 80, 80, (Uint8)(200 * a)}, 40);
    }

    // 基地中毒：绿色气泡往上冒，跟顶栏的"中毒"字样对应
    if (world.player.isBasePoisoned()) {
        shape::circleOutline(r, bx, by, 30.f, {120, 235, 120, 120}, 32);
        for (int i = 0; i < 3; ++i) {
            float t = std::fmod(playTime * 0.8f + i * 0.33f, 1.f);
            float px = bx + std::sin(playTime * 3.f + i * 2.f) * 16.f;
            float py = by + 10.f - t * 30.f;
            shape::fillCircle(r, px, py, 3.2f,
                              {140, 240, 120, (Uint8)(180 * (1.f - t))});
        }
    }

    // 4. 地图外框
    shape::outlineRect(r, ox - 2, oy - 2,
                       world.map.getWidth() * (float)world.map.getTileSize() + 4,
                       world.map.getHeight() * (float)world.map.getTileSize() + 4,
                       {70, 82, 110, 200}, 2.f);
}

// ============================================================
//  塔 / 怪 / 子弹
// ============================================================
void GameScene::drawTower(SDL_Renderer* r, const Tower& t, float ox, float oy, bool selected) {
    float x = t.getPos().x + ox;
    float y = t.getPos().y + oy;
    SDL_Color c = towerColor(t.getType());

    if (selected) {
        shape::dashedCircle(r, x, y, t.getRange(), {255, 210, 80, 170}, 48);
    }

    // 底座 + 阴影
    shape::fillCircle(r, x + 2, y + 3, 21.f, {0, 0, 0, 110});
    shape::fillCircle(r, x, y, 20.f, {26, 30, 42, 255});
    shape::circleOutline(r, x, y, 20.f, selected ? SDL_Color{255, 210, 80, 255}
                                                : SDL_Color{70, 80, 104, 255}, 28);

    drawTowerGlyph(r, t.getType(), x, y, 1.f, t.getTurretAngle(), t.getMuzzleFlash(), playTime);

    if (t.getType() == TowerType::Gold) {
        // 金库不转向，用一点金色光晕提示它在产钱
        float pulse = 0.5f + 0.5f * std::sin(playTime * 2.f);
        shape::circleOutline(r, x, y, 24.f + pulse * 2.f, {255, 220, 120, 80}, 24);
    }

    // 等级小点：升一级亮一颗（最多 5 颗）
    for (int i = 0; i < cfg::MAX_LEVEL; ++i) {
        float px = x - 12.f + i * 6.f;
        bool on = i < t.getLevel();
        shape::fillCircle(r, px, y + 25.f, 2.3f,
                          on ? SDL_Color{255, 214, 96, 255} : SDL_Color{70, 76, 92, 255});
    }
}

void GameScene::drawMonster(SDL_Renderer* r, const Monster& m, float ox, float oy) {
    float x = m.getPos().x + ox;
    float y = m.getPos().y + oy;
    float rad = m.getRadius();
    SDL_Color body = m.getColor();

    if (m.getHitFlash() > 0.f) {
        float k = std::min(1.f, m.getHitFlash() / 0.12f);
        body = shape::mix(body, {255, 255, 255, 255}, 0.85f * k);
    }
    SDL_Color edge = shape::shade(body, -0.35f);
    SDL_FPoint f = m.getFacing();
    float perpX = -f.y, perpY = f.x;

    // 影子
    shape::fillCircle(r, x + 1.f, y + rad * 0.55f, rad * 0.95f, {0, 0, 0, 70});

    switch (m.getType()) {
        case MonsterType::ORDINARY:
            shape::fillCircle(r, x, y, rad, body);
            shape::circleOutline(r, x, y, rad, edge, 20);
            break;

        case MonsterType::TANK:
            shape::fillRoundRect(r, x - rad, y - rad, rad * 2, rad * 2, rad * 0.35f, body);
            shape::roundRectOutline(r, x - rad, y - rad, rad * 2, rad * 2, rad * 0.35f, edge, 2.f);
            shape::fillRect(r, x - rad * 0.6f, y - rad * 0.25f, rad * 1.2f, rad * 0.5f,
                            shape::shade(body, -0.18f));
            break;

        case MonsterType::FAST: {
            float tipX = x + f.x * rad * 1.5f;
            float tipY = y + f.y * rad * 1.5f;
            float backX = x - f.x * rad * 0.8f;
            float backY = y - f.y * rad * 0.8f;
            shape::fillTriangle(r, tipX, tipY,
                                backX + perpX * rad, backY + perpY * rad,
                                backX - perpX * rad, backY - perpY * rad, body);
            break;
        }

        case MonsterType::SPLIT:
            shape::fillCircle(r, x, y, rad, body);
            shape::circleOutline(r, x, y, rad, edge, 20);
            shape::fillCircle(r, x, y, rad * 0.5f, shape::shade(body, -0.22f));
            shape::fillCircle(r, x, y, rad * 0.22f, {245, 225, 255, 230});
            break;

        case MonsterType::BOM: {
            shape::fillCircle(r, x, y, rad, body);
            shape::circleOutline(r, x, y, rad, edge, 20);
            for (int i = 0; i < 8; ++i) {
                float a = i * 0.7853982f;
                float x1 = x + std::cos(a) * rad;
                float y1 = y + std::sin(a) * rad;
                float x2 = x + std::cos(a) * (rad + 4.f);
                float y2 = y + std::sin(a) * (rad + 4.f);
                shape::line(r, x1, y1, x2, y2, {230, 120, 80, 220});
            }
            // 引线 + 火花
            shape::line(r, x, y - rad, x, y - rad - 8.f, {200, 190, 160, 220});
            float spark = 0.5f + 0.5f * std::sin(playTime * 20.f);
            shape::fillCircle(r, x, y - rad - 9.f, 3.f + spark * 1.5f, {255, 180, 70, 220});
            break;
        }

        case MonsterType::POISON: {
            SDL_FPoint pts[6];
            for (int i = 0; i < 6; ++i) {
                float a = i * 1.0471976f;
                pts[i] = {x + std::cos(a) * rad, y + std::sin(a) * rad};
            }
            for (int i = 0; i < 6; ++i) {
                shape::fillTriangle(r, x, y, pts[i].x, pts[i].y,
                                    pts[(i + 1) % 6].x, pts[(i + 1) % 6].y, body);
            }
            for (int i = 0; i < 2; ++i) {
                float a = playTime * 2.f + i * 3.1f;
                shape::fillCircle(r, x + std::cos(a) * rad * 0.45f,
                                  y + std::sin(a) * rad * 0.45f, rad * 0.18f,
                                  {210, 255, 180, 220});
            }
            break;
        }

        case MonsterType::BOSS: {
            shape::fillCircle(r, x, y, rad, body);
            shape::circleOutline(r, x, y, rad, {255, 180, 190, 220}, 32);
            for (int i = 0; i < 10; ++i) {
                float a = i * 0.6283185f + playTime * 0.5f;
                shape::fillTriangle(r, x + std::cos(a) * (rad + 9.f),
                                    y + std::sin(a) * (rad + 9.f),
                                    x + std::cos(a + 0.18f) * rad,
                                    y + std::sin(a + 0.18f) * rad,
                                    x + std::cos(a - 0.18f) * rad,
                                    y + std::sin(a - 0.18f) * rad,
                                    {220, 70, 90, 220});
            }
            // 王冠
            for (int i = -1; i <= 1; ++i) {
                shape::fillTriangle(r, x + i * 9.f, y - rad - 16.f,
                                    x + i * 9.f - 5.f, y - rad - 4.f,
                                    x + i * 9.f + 5.f, y - rad - 4.f,
                                    {255, 210, 90, 255});
            }
            break;
        }
    }

    // 眼睛：朝行进方向看
    float ex = x + f.x * rad * 0.42f;
    float ey = y + f.y * rad * 0.42f;
    for (int side = -1; side <= 1; side += 2) {
        float ox2 = perpX * rad * 0.38f * side;
        float oy2 = perpY * rad * 0.38f * side;
        shape::fillCircle(r, ex + ox2, ey + oy2, rad * 0.26f, {250, 250, 245, 255});
        shape::fillCircle(r, ex + ox2 + f.x * rad * 0.1f, ey + oy2 + f.y * rad * 0.1f,
                          rad * 0.13f, {24, 24, 30, 255});
    }

    // 血条
    float bw = std::max(26.f, rad * 2.6f);
    float bh = 4.f;
    float bx = x - bw * 0.5f;
    float by = y - rad - 12.f;
    shape::fillRect(r, bx - 1, by - 1, bw + 2, bh + 2, {10, 12, 16, 210});
    float ratio = m.getHpRatio();
    SDL_Color hpc = ratio > 0.6f ? SDL_Color{90, 215, 110, 255}
                    : ratio > 0.3f ? SDL_Color{240, 200, 70, 255}
                                   : SDL_Color{235, 80, 80, 255};
    shape::fillRect(r, bx, by, bw * ratio, bh, hpc);

    if (m.isSlowed())
        shape::circleOutline(r, x, y, rad + 4.f, {110, 210, 255, 150}, 24);
    if (m.isBurning()) {
        for (int i = 0; i < 2; ++i) {
            float a = playTime * 6.f + i * 3.14f;
            shape::fillCircle(r, x + std::cos(a) * rad * 0.7f,
                              y - rad * 0.8f - std::fabs(std::sin(a)) * 5.f, 2.2f,
                              {255, 150, 60, 200});
        }
    }

    if (m.isBoss()) {
        drawTextCentered(r, "BOSS", x, by - 20.f, 11, 255, 120, 130, 230);
    }
}

void GameScene::drawBullet(SDL_Renderer* r, const Bullet& b, float ox, float oy) {
    float x = b.getPos().x + ox;
    float y = b.getPos().y + oy;
    SDL_Color c = b.getColor();
    SDL_FPoint d = b.getDir();
    float rad = b.getRadius();

    shape::line(r, x - d.x * 16.f, y - d.y * 16.f, x, y,
                shape::withAlpha(c, 90));
    shape::fillCircle(r, x, y, rad * 2.3f, shape::withAlpha(c, 45));
    shape::fillCircle(r, x, y, rad, c);
    shape::fillCircle(r, x, y, rad * 0.45f, {255, 255, 240, 230});
}

// ============================================================
//  放置预览
// ============================================================
void GameScene::drawPlacementGhost(SDL_Renderer* r, float ox, float oy) {
    if (!placing || hoverCol < 0 || hoverRow < 0) return;

    int ts = world.map.getTileSize();
    float x = ox + hoverCol * (float)ts;
    float y = oy + hoverRow * (float)ts;

    bool buildable = world.map.isBuildable(hoverCol, hoverRow);
    bool afford = world.player.getGold() >= world.player.getTowerCost();
    SDL_Color c = (buildable && afford) ? SDL_Color{90, 230, 140, 255}
                                        : SDL_Color{255, 90, 90, 255};

    shape::fillRect(r, x + 2, y + 2, ts - 4.f, ts - 4.f, shape::withAlpha(c, 55));
    shape::outlineRect(r, x + 2, y + 2, ts - 4.f, ts - 4.f, shape::withAlpha(c, 220), 2.f);

    float cx = x + ts * 0.5f;
    float cy = y + ts * 0.5f;
    if (buildable) {
        shape::dashedCircle(r, cx, cy, TowerFactory::rangeOf(selectedType),
                            shape::withAlpha(c, 170), 48);
        shape::fillCircle(r, cx, cy, 22.f, shape::withAlpha(towerColor(selectedType), 150));
        drawTowerGlyph(r, selectedType, cx, cy, 1.f, -1.5707963f, 0.f, playTime);
    } else {
        shape::line(r, cx - 12, cy - 12, cx + 12, cy + 12, {255, 110, 110, 220});
        shape::line(r, cx + 12, cy - 12, cx - 12, cy + 12, {255, 110, 110, 220});
    }

    if (!afford) {
        char buf[48];
        std::snprintf(buf, sizeof(buf), "差 %d 金币",
                      world.player.getTowerCost() - world.player.getGold());
        drawTextCentered(r, buf, cx, y + ts + 4.f, 12, 255, 120, 110, 230);
    }
}

// ============================================================
//  顶栏
// ============================================================
void GameScene::drawTopBar(SDL_Renderer* r) {
    shape::fillRect(r, 0, 0, cfg::LOGICAL_W, kTopH, {18, 21, 30, 248});
    shape::fillRect(r, 0, kTopH - 2, cfg::LOGICAL_W, 2, {70, 82, 110, 160});

    drawTextAt(r, "I坤塔防", 20, 8, 26, 245, 248, 255);
    drawTextAt(r, "TOWER DEFENSE", 22, 40, 10, 140, 150, 175);

    shape::fillRect(r, 205, 12, 1, 40, {60, 68, 88, 200});

    coinIcon(r, 232, 32, 12);
    drawTextAt(r, "金币", 252, 7, 11, 150, 158, 178);
    drawTextAt(r, std::to_string(world.player.getGold()), 252, 20, 24, 255, 214, 100);

    shape::fillRect(r, 380, 12, 1, 40, {60, 68, 88, 200});

    drawTextAt(r, "基地", 396, 7, 11, 150, 158, 178);
    float hpRatio = world.player.getBaseHealthRatio();
    drawHealthBar(r, 396, 24, 190, 18, hpRatio);
    char hpText[48];
    std::snprintf(hpText, sizeof(hpText), "%d / %d", world.player.getBaseHealth(),
                  world.player.getMaxBaseHealth());
    drawTextCentered(r, hpText, 491, 27, 12, 255, 255, 255, 235);
    if (world.player.isBasePoisoned()) {
        drawTextAt(r, "中毒", 590, 26, 11, 140, 235, 120);
    }

    shape::fillRect(r, 610, 12, 1, 40, {60, 68, 88, 200});

    char waveText[64];
    std::snprintf(waveText, sizeof(waveText), "第 %d / %d 波", world.waves.getWaveNumber(),
                  world.waves.getTotalWaves());
    drawTextAt(r, waveText, 620, 8, 16, 230, 236, 250);
    std::snprintf(waveText, sizeof(waveText), "场上 %d 只 · 击杀 %d",
                  world.getAliveCount(), world.player.getKills());
    drawTextAt(r, waveText, 620, 32, 11, 150, 158, 178);

    speedBtn.Render(r);
    pauseBtn.Render(r);
}

// ============================================================
//  右侧：波次 + 商店
// ============================================================
void GameScene::drawSidePanel(SDL_Renderer* r) {
    shape::fillRoundRect(r, kPanelX, kPanelY, kPanelW, kPanelH, 10, panelBg());
    shape::roundRectOutline(r, kPanelX, kPanelY, kPanelW, kPanelH, 10, panelBorder(), 1.f);

    char buf[96];
    std::snprintf(buf, sizeof(buf), "第 %d / %d 波", world.waves.getWaveNumber(),
                  world.waves.getTotalWaves());
    drawTextAt(r, buf, 660, 84, 18, 235, 240, 250);
    textRight(r, "场上 " + std::to_string(world.getAliveCount()) + " 只", 960, 88, 11, muted());

    if (world.waves.isSpawning()) {
        drawTextAt(r, "出怪中", 660, 106, 24, 140, 230, 170);
        float prog = world.waves.getWaveProgress();
        shape::fillRect(r, 660, 136, 300, 6, {40, 46, 60, 255});
        shape::fillRect(r, 660, 136, 300 * prog, 6, {90, 210, 140, 255});
    } else if (world.waves.hasNextWave()) {
        std::snprintf(buf, sizeof(buf), "%d", (int)std::ceil(world.waves.getCountdown()));
        drawTextAt(r, buf, 660, 100, 34, 255, 206, 100);
        drawTextAt(r, "秒后下一波", 704, 118, 13, 170, 180, 200);
    } else {
        drawTextAt(r, "最后一波", 660, 106, 24, 255, 170, 150);
    }

    nextWaveBtn.Render(r);

    drawTextAt(r, "下一波：", 660, 192, 11, 150, 158, 178);
    std::string preview = world.waves.describeNextWave();
    drawTextAt(r, preview, 714, 191, 11, 210, 218, 235);

    drawTextAt(r, "建造", 660, 212, 14, 235, 240, 250);
    textRight(r, "1-6 快捷键", 960, 214, 10, muted());

    for (int i = 0; i < 6; ++i) drawShopCard(r, i);

    drawTextAt(r, "点卡片 → 点地图绿色空地放置", 660, 502, 11, 150, 158, 178);
    drawTextAt(r, "右键取消 · U 撤销 · F 倍速", 660, 520, 11, 150, 158, 178);
    drawTextAt(r, "空格暂停 · 点塔可升级/出售", 660, 538, 11, 150, 158, 178);
}

void GameScene::drawShopCard(SDL_Renderer* r, int index) {
    const ShopCard& card = cards[(size_t)index];
    bool hovered = index == hoveredCard;
    bool selected = placing && selectedType == card.type;
    int cost = TowerFactory::costOf(card.type);
    bool afford = world.player.getGold() >= cost;
    SDL_FRect rc = card.rect;

    SDL_Color bg = selected ? SDL_Color{48, 60, 54, 255}
                            : (hovered ? SDL_Color{44, 50, 68, 255} : SDL_Color{34, 38, 52, 255});
    if (!afford) bg = {30, 32, 42, 255};

    shape::fillRoundRect(r, rc.x, rc.y, rc.w, rc.h, 8, bg);
    shape::roundRectOutline(r, rc.x, rc.y, rc.w, rc.h, 8,
                            selected ? SDL_Color{255, 210, 80, 255} : SDL_Color{56, 64, 84, 255},
                            selected ? 2.f : 1.f);

    // 左上角快捷键
    char key[8];
    std::snprintf(key, sizeof(key), "%d", index + 1);
    shape::fillCircle(r, rc.x + 12, rc.y + 12, 8.f, {24, 28, 38, 255});
    drawTextCentered(r, key, rc.x + 12, rc.y + 5, 10, 170, 180, 200);

    // 图标
    shape::fillCircle(r, rc.x + 32, rc.y + 44, 18.f, {22, 26, 36, 255});
    shape::circleOutline(r, rc.x + 32, rc.y + 44, 18.f, {60, 70, 90, 255}, 20);
    drawTowerGlyph(r, card.type, rc.x + 32, rc.y + 44, 0.82f, -1.5707963f, 0.f, playTime);

    drawTextAt(r, towerName(card.type), rc.x + 54, rc.y + 8, 16, 238, 242, 250);

    coinIcon(r, rc.x + 60, rc.y + 36, 6.f);
    drawTextAt(r, std::to_string(cost), rc.x + 70, rc.y + 27, 14,
               afford ? 255 : 255, afford ? 210 : 110, afford ? 100 : 110);

    drawTextAt(r, towerDescription(card.type), rc.x + 54, rc.y + 54, 10, 140, 150, 175);

    if (!afford) {
        shape::fillRoundRect(r, rc.x, rc.y, rc.w, rc.h, 8, {8, 10, 14, 90});
    }
}

// ============================================================
//  底部检视栏
// ============================================================
void GameScene::drawInspector(SDL_Renderer* r) {
    shape::fillRoundRect(r, 20, kInspectY, 920, kInspectH, 10, panelBg());
    shape::roundRectOutline(r, 20, kInspectY, 920, kInspectH, 10, panelBorder(), 1.f);

    Tower* t = selectedTower();
    if (!t) {
        drawTextAt(r, "作战提示", 36, 578, 16, 235, 240, 250);
        drawTextAt(r, "① 右侧点塔卡（或按 1-6）  ② 点地图绿色空地放置  ③ 右键取消放置",
                   36, 604, 13, 165, 174, 196);
        drawTextAt(r, "空格 暂停 · F 倍速 · U 撤销 · 点已建塔可升级 / 出售 / 改索敌",
                   36, 628, 13, 165, 174, 196);
        drawTextAt(r, "下一波：" + world.waves.describeNextWave(), 36, 652, 12, 255, 205, 120);
        return;
    }

    // 左侧：图标
    shape::fillCircle(r, 60, 626, 30.f, {22, 26, 36, 255});
    shape::circleOutline(r, 60, 626, 30.f, {70, 82, 106, 255}, 28);
    drawTowerGlyph(r, t->getType(), 60, 626, 1.15f, t->getTurretAngle(), 0.f, playTime);

    // 名称 + 等级
    char title[96];
    std::snprintf(title, sizeof(title), "%s  Lv.%d", towerName(t->getType()), t->getLevel());
    drawTextAt(r, title, 100, 578, 20, 240, 244, 252);

    char line1[160];
    if (t->getType() == TowerType::Gold) {
        // 金库产量是 GoldTower 的私有数据，这里只显示节奏；具体产量由商店说明
        std::snprintf(line1, sizeof(line1), "每 %.1f 秒产一次金币 · 升级提升产量",
                      t->getFireRate());
    } else {
        std::snprintf(line1, sizeof(line1),
                      "伤害 %.0f  ·  射程 %.0f  ·  攻速 %.2f/s  ·  索敌 %s",
                      t->getDamage(), t->getRange(), 1.f / std::max(0.1f, t->getFireRate()),
                      t->getTargetModeName());
    }
    drawTextAt(r, line1, 100, 606, 13, 170, 180, 202);

    char line2[160];
    std::snprintf(line2, sizeof(line2), "累计投入 %d 金币  ·  出售返还 %d  ·  下一级 +25%% 伤害",
                  t->getInvested(), t->getSellValue());
    drawTextAt(r, line2, 100, 630, 12, 150, 158, 178);
    drawTextAt(r, "点击右侧按钮升级 / 出售；「目标」按钮切换索敌优先级", 100, 652, 11,
               120, 130, 155);

    // 右侧按钮
    targetBtn.Render(r);
    upgradeBtn.Render(r);
    sellBtn.Render(r);
}

// ============================================================
//  横幅 / 吐司 / 暂停
// ============================================================
void GameScene::drawBannerAndToast(SDL_Renderer* r) {
    if (bannerTime > 0.f) {
        float elapsed = bannerMax - bannerTime;
        float a = std::min({elapsed / 0.18f, bannerTime / 0.45f, 1.f});
        Uint8 av = (Uint8)(a * 255.f);

        shape::fillRoundRect(r, 20, 190, 600, 84, 12, {10, 12, 18, (Uint8)(160 * a)});
        shape::fillRect(r, 40, 192, 560, 2, shape::withAlpha(bannerColor, (Uint8)(150 * a)));
        shape::fillRect(r, 40, 270, 560, 2, shape::withAlpha(bannerColor, (Uint8)(150 * a)));

        drawTextCentered(r, bannerTitle, 320, 202, 32, bannerColor.r, bannerColor.g,
                         bannerColor.b, av);
        drawTextCentered(r, bannerSub, 320, 246, 13, 220, 228, 245, (Uint8)(av * 0.85f));
    }

    if (toastTime > 0.f) {
        float a = std::min(1.f, toastTime / 0.35f);
        int tw = 0, th = 0;
        measureText(toastText, 14, &tw, &th);
        float w = tw + 36.f;
        float x = 320.f - w * 0.5f;
        shape::fillRoundRect(r, x, 500, w, 34, 8, {10, 12, 18, (Uint8)(190 * a)});
        shape::roundRectOutline(r, x, 500, w, 34, 8, shape::withAlpha(toastColor, (Uint8)(160 * a)), 1.f);
        drawTextCentered(r, toastText, 320, 507, 14, toastColor.r, toastColor.g, toastColor.b,
                         (Uint8)(255 * a));
    }
}

void GameScene::drawPauseOverlay(SDL_Renderer* r) {
    shape::fillRect(r, 0, 0, (float)cfg::LOGICAL_W, (float)cfg::LOGICAL_H, {4, 5, 9, 195});

    shape::fillRoundRect(r, 290, 170, 420, 340, 14, {24, 27, 38, 252});
    shape::roundRectOutline(r, 290, 170, 420, 340, 14, {90, 100, 130, 255}, 2.f);

    drawTextCentered(r, "已暂停", 500, 196, 34, 240, 244, 255);
    char buf[128];
    std::snprintf(buf, sizeof(buf), "第 %d / %d 波 · 击杀 %d · 金币 %d",
                  world.waves.getWaveNumber(), world.waves.getTotalWaves(),
                  world.player.getKills(), world.player.getGold());
    drawTextCentered(r, buf, 500, 244, 13, 160, 170, 195);

    resumeBtn.Render(r);
    restartBtn.Render(r);
    menuBtn.Render(r);

    drawTextCentered(r, "ESC / 空格 继续", 500, 482, 11, 130, 140, 165);
}

void GameScene::drawFloaters(SDL_Renderer* r, float ox, float oy) {
    for (const auto& f : floaters) {
        float a = std::max(0.f, f.life / f.maxLife);
        drawTextCentered(r, f.text, f.pos.x + ox + 1.f, f.pos.y + oy + 1.f, 15, 0, 0, 0,
                         (Uint8)(a * 160));
        drawTextCentered(r, f.text, f.pos.x + ox, f.pos.y + oy, 15, f.color.r, f.color.g,
                         f.color.b, (Uint8)(a * 255));
    }
}
