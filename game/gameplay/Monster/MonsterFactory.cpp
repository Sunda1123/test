#include "MonsterFactory.h"

std::unordered_map<MonsterType, MonsterCreator>& MonsterFactory::table() {
    static std::unordered_map<MonsterType, MonsterCreator> t;
    return t;
}

void MonsterFactory::registerMonster(MonsterType type, MonsterCreator fn) {
    table()[type] = std::move(fn);
}

std::unique_ptr<Monster> MonsterFactory::create(MonsterType type, float x, float y) {
    auto it = table().find(type);
    if (it == table().end()) return nullptr;
    return it->second(x, y);
}

bool MonsterFactory::has(MonsterType type) {
    return table().find(type) != table().end();
}

const char* monsterName(MonsterType type) {
    switch (type) {
        case MonsterType::ORDINARY: return "普通怪";
        case MonsterType::TANK:     return "坦克";
        case MonsterType::FAST:     return "快跑怪";
        case MonsterType::SPLIT:    return "分裂怪";
        case MonsterType::BOM:      return "自爆怪";
        case MonsterType::POISON:   return "毒怪";
        case MonsterType::BOSS:     return "BOSS";
    }
    return "未知";
}

SDL_Color monsterColor(MonsterType type) {
    switch (type) {
        case MonsterType::ORDINARY: return {226, 88, 74, 255};
        case MonsterType::TANK:     return {150, 105, 75, 255};
        case MonsterType::FAST:     return {250, 190, 60, 255};
        case MonsterType::SPLIT:    return {168, 88, 214, 255};
        case MonsterType::BOM:      return {92, 96, 110, 255};
        case MonsterType::POISON:   return {112, 200, 92, 255};
        case MonsterType::BOSS:     return {205, 45, 70, 255};
    }
    return {255, 255, 255, 255};
}
