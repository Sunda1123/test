#include "Map.h"
#include "../../../third_party/json.hpp"
#include "../../../engine/render/Shape.h"

#include <fstream>
#include <iostream>

using json = nlohmann::json;

bool Map::loadFromJson(const std::string& filepath) {
    std::ifstream file(filepath);
    if (!file.is_open()) {
        std::cerr << "[Map] 无法打开地图文件: " << filepath << std::endl;
        return false;
    }

    json j;
    try {
        file >> j;
    } catch (const std::exception& e) {
        std::cerr << "[Map] JSON 解析失败: " << e.what() << std::endl;
        return false;
    }

    // ---- 必要字段 ----
    if (!j.is_object() || !j.contains("width") || !j.contains("height") ||
        !j.contains("tileSize") || !j.contains("tiles") || !j.contains("path")) {
        std::cerr << "[Map] 缺少 width/height/tileSize/tiles/path 字段" << std::endl;
        return false;
    }

    width = j["width"].get<int>();
    height = j["height"].get<int>();
    tileSize = j["tileSize"].get<int>();

    if (width <= 0 || height <= 0 || width > 64 || height > 64 ||
        tileSize <= 0 || tileSize > 160) {
        std::cerr << "[Map] 尺寸不合法: " << width << "x" << height
                  << " tile=" << tileSize << std::endl;
        return false;
    }

    // ---- tiles：必须是 height 行、每行 width 列 ----
    const auto& rows = j["tiles"];
    if (!rows.is_array() || (int)rows.size() != height) {
        std::cerr << "[Map] tiles 行数与 height 不符" << std::endl;
        return false;
    }

    tiles.assign((size_t)width * height, Tile{});
    for (int y = 0; y < height; ++y) {
        if (!rows[(size_t)y].is_array() || (int)rows[(size_t)y].size() != width) {
            std::cerr << "[Map] tiles 第 " << y << " 行列数与 width 不符" << std::endl;
            return false;
        }
        for (int x = 0; x < width; ++x) {
            int val = rows[(size_t)y][(size_t)x].get<int>();
            if (val < 0 || val > 4) {
                std::cerr << "[Map] tiles[" << y << "][" << x << "] 非法类型 " << val << std::endl;
                return false;
            }
            at(x, y).type = static_cast<TileType>(val);
            at(x, y).occupied = false;
        }
    }

    // ---- path：非空，且每个点都在地图内 ----
    const auto& path = j["path"];
    if (!path.is_array() || path.empty()) {
        std::cerr << "[Map] path 为空" << std::endl;
        return false;
    }

    pathPoints.clear();
    for (const auto& point : path) {
        if (!point.is_array() || point.size() < 2) {
            std::cerr << "[Map] path 里有非法坐标点" << std::endl;
            return false;
        }
        int px = point[0].get<int>();
        int py = point[1].get<int>();
        if (!isInside(px, py)) {
            std::cerr << "[Map] path 坐标越界: " << px << "," << py << std::endl;
            return false;
        }
        pathPoints.push_back({px * tileSize + tileSize / 2.0f,
                              py * tileSize + tileSize / 2.0f});
    }

    // 出生点和基地必须真的存在
    bool hasSpawn = false, hasBase = false;
    for (const auto& t : tiles) {
        if (t.type == TileType::SPAWN) hasSpawn = true;
        if (t.type == TileType::BASE) hasBase = true;
    }
    if (!hasSpawn || !hasBase) {
        std::cerr << "[Map] 地图缺少 SPAWN 或 BASE 格子" << std::endl;
        return false;
    }

    return true;
}

bool Map::isBuildable(int x, int y) const {
    if (!isInside(x, y)) return false;
    return at(x, y).type == TileType::BUILDABLE && !at(x, y).occupied;
}

bool Map::occupy(int x, int y) {
    if (!isBuildable(x, y)) return false;
    at(x, y).occupied = true;
    return true;
}

bool Map::isOccupied(int x, int y) const {
    if (!isInside(x, y)) return false;
    return at(x, y).occupied;
}

bool Map::release(int x, int y) {
    if (!isInside(x, y)) return false;
    at(x, y).occupied = false;
    return true;
}

void Map::render(SDL_Renderer* renderer, float originX, float originY) const {
    // 底：一整块深色（格线色），再用内嵌色块盖出"瓷砖缝"
    const SDL_Color grid{14, 16, 24, 255};
    shape::fillRect(renderer, originX, originY,
                    (float)(width * tileSize), (float)(height * tileSize), grid);

    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            SDL_FRect rect{originX + (float)(x * tileSize) + 1.5f,
                           originY + (float)(y * tileSize) + 1.5f,
                           (float)tileSize - 3.f, (float)tileSize - 3.f};

            TileType type = at(x, y).type;
            SDL_Color fill{28, 32, 44, 255};

            switch (type) {
                case TileType::EMPTY:     fill = {24, 27, 38, 255}; break;
                case TileType::BUILDABLE: fill = {34, 66, 52, 255}; break;
                case TileType::PATH:      fill = {62, 68, 86, 255}; break;
                case TileType::SPAWN:     fill = {120, 30, 46, 255}; break;
                case TileType::BASE:      fill = {30, 90, 120, 255}; break;
            }
            shape::fillRect(renderer, rect.x, rect.y, rect.w, rect.h, fill);

            // 可建造格：中间点一个小点，暗示"可以放东西"
            if (type == TileType::BUILDABLE) {
                SDL_Color dot{92, 150, 108, 255};
                if (at(x, y).occupied) dot = {120, 120, 130, 255};
                shape::fillCircle(renderer, rect.x + rect.w * 0.5f, rect.y + rect.h * 0.5f,
                                  2.2f, dot);
            }

            // 路：整块浅色平面 + 细内框，别做成"套娃方框"那么碎
            if (type == TileType::PATH) {
                shape::fillRect(renderer, rect.x + 2, rect.y + 2,
                                rect.w - 4, rect.h - 4, {74, 80, 100, 255});
                shape::outlineRect(renderer, rect.x + 2, rect.y + 2,
                                   rect.w - 4, rect.h - 4, {58, 64, 82, 255}, 1.f);
            }
        }
    }
}
