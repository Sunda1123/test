#pragma once
#include "Monster.h"
#include <functional>
#include <memory>
#include <unordered_map>

// ============================================================
//  MonsterFactory —— 和 TowerFactory 同款的"报名制"工厂
//  每种怪在自己的 .cpp 末尾报名；Player 只认识 MonsterType，不认识具体类。
//  加新怪 = 新建一个文件 + 在 build 列表里加一行，别的文件一个字不用改。
// ============================================================
using MonsterCreator = std::function<std::unique_ptr<Monster>(float, float)>;

class MonsterFactory {
public:
    static void registerMonster(MonsterType type, MonsterCreator fn);
    static std::unique_ptr<Monster> create(MonsterType type, float x, float y);
    static bool has(MonsterType type);

private:
    static std::unordered_map<MonsterType, MonsterCreator>& table();
};

// 怪的中文名（UI 用；查不到返回"未知"）
const char* monsterName(MonsterType type);

// 怪的代表色（事件/UI 里没有 Monster 对象时也能拿到颜色）
SDL_Color monsterColor(MonsterType type);
