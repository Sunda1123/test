#pragma once
#include <SDL3/SDL.h>
#include <cstdint>
#include <string>
#include <vector>

enum class TileType : uint8_t { EMPTY = 0, BUILDABLE = 1, PATH = 2, SPAWN = 3, BASE = 4 };

struct Tile {
    TileType type = TileType::EMPTY;
    bool occupied = false;
};

// ============================================================
//  Map（v2）
//  · JSON 读图加了完整校验（尺寸/行数列数/坐标越界），坏图直接拒绝而不是越界崩
//  · 渲染改成"深色格线 + 内嵌色块"，比纯色大砖块耐看
//  · 对外补了 getTileType / getSpawnPoint / getBasePoint，UI 不用猜
// ============================================================
class Map {
public:
    Map() = default;

    bool loadFromJson(const std::string& filepath);
    void render(SDL_Renderer* renderer, float originX = 0.f, float originY = 0.f) const;

    const std::vector<SDL_FPoint>& getPath() const { return pathPoints; }
    SDL_FPoint getSpawnPoint() const { return pathPoints.empty() ? SDL_FPoint{0, 0} : pathPoints.front(); }
    SDL_FPoint getBasePoint() const { return pathPoints.empty() ? SDL_FPoint{0, 0} : pathPoints.back(); }

    bool isBuildable(int x, int y) const;
    bool isOccupied(int x, int y) const;
    bool occupy(int x, int y);
    bool release(int x, int y);

    bool isInside(int x, int y) const { return x >= 0 && y >= 0 && x < width && y < height; }
    TileType getTileType(int x, int y) const {
        return isInside(x, y) ? at(x, y).type : TileType::EMPTY;
    }

    int getWidth() const { return width; }
    int getHeight() const { return height; }
    int getTileSize() const { return tileSize; }

private:
    int width = 0, height = 0, tileSize = 60;
    std::vector<Tile> tiles;
    std::vector<SDL_FPoint> pathPoints;

    Tile& at(int x, int y) { return tiles[(size_t)y * width + x]; }
    const Tile& at(int x, int y) const { return tiles[(size_t)y * width + x]; }
};
