#include "TowerFactory.h"

#include <unordered_map>

std::unordered_map<TowerType, TowerCreator>& TowerFactory::table() {
    static std::unordered_map<TowerType, TowerCreator> t;
    return t;
}

void TowerFactory::registerTower(TowerType type, TowerCreator fn) {
    table()[type] = fn;
}

std::unique_ptr<Tower> TowerFactory::create(TowerType type, float x, float y) {
    auto it = table().find(type);
    if (it == table().end()) return nullptr;
    return it->second(x, y);
}

int TowerFactory::costOf(TowerType type) {
    // 价格是塔自己的事（各塔构造函数里写的），这里造一个临时塔问一次就缓存
    static std::unordered_map<TowerType, int> cache;
    auto hit = cache.find(type);
    if (hit != cache.end()) return hit->second;

    auto t = create(type, 0.f, 0.f);
    int cost = t ? t->getCost() : 0;
    cache[type] = cost;
    return cost;
}

float TowerFactory::rangeOf(TowerType type) {
    static std::unordered_map<TowerType, float> cache;
    auto hit = cache.find(type);
    if (hit != cache.end()) return hit->second;

    auto t = create(type, 0.f, 0.f);
    float range = t ? t->getRange() : 100.f;
    cache[type] = range;
    return range;
}
