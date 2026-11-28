#pragma once
#include "Tower.h"
#include <memory>
#include <functional>
#include <unordered_map>

// "造塔动作"的类型：喂坐标 → 吐一座塔
// 用 std::function 而不是裸函数指针：lambda 返回子类时，函数指针签名转不过去；
// std::function 做类型擦除，自动接受 unique_ptr<ArrowTower> → unique_ptr<Tower>
using TowerCreator = std::function<std::unique_ptr<Tower>(float, float)>;

class TowerFactory {
public:
    static std::unique_ptr<Tower> create(TowerType type, float x, float y);
    static void registerTower(TowerType type, TowerCreator fn);
    static int costOf(TowerType type);    // 查价格（缓存，UI 每帧问也不心疼）
    static float rangeOf(TowerType type); // 查射程（放置预览画圈用）

private:
    static std::unordered_map<TowerType, TowerCreator>& table();
};
