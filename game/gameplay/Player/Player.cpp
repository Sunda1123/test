#include "Player.h"
#include "../Monster/MonsterFactory.h"
#include "../Tower/TowerFactory.h"
#include "../GameConfig.h"

#include <algorithm>
#include <cmath>

Player::Player() { initStats(); }

void Player::initStats() {
    initialGold = cfg::START_GOLD;
    gold = cfg::START_GOLD;
    maxBaseHealth = cfg::START_BASE_HP;
    baseHealth = cfg::START_BASE_HP;
}

int Player::placeTower(float x, float y) {
    if ((int)towers.size() >= cfg::MAX_TOWERS) return 0;

    auto t = TowerFactory::create(towerType, x, y);
    if (!t) return 0;

    int cost = t->getCost();
    if (gold < cost) return 0;

    gold -= cost;
    towers.push_back(std::move(t));
    ++towersBuilt_;
    return cost;
}

int Player::getTowerCost() const {
    return TowerFactory::costOf(towerType);
}

void Player::addGold(int amount) {
    if (amount > 0) goldEarned_ += amount;
    gold += amount;
    if (gold < 0) gold = 0;
}

void Player::addGoldRaw(int amount) {
    gold += amount;
    if (gold < 0) gold = 0;
}

Monster* Player::spawnMonster(MonsterType type, float x, float y,
                              float hpMul, float speedMul) {
    if ((int)monsters.size() >= cfg::MAX_MONSTERS) return nullptr;
    auto m = MonsterFactory::create(type, x, y);
    if (!m) return nullptr;
    if (hpMul != 1.f || speedMul != 1.f) m->scaleStats(hpMul, speedMul);
    Monster* raw = m.get();
    monsters.push_back(std::move(m));
    return raw;
}

void Player::addMonster(std::unique_ptr<Monster> monster) {
    if (!monster) return;
    if ((int)monsters.size() >= cfg::MAX_MONSTERS) return;
    monsters.push_back(std::move(monster));
}

std::unique_ptr<Tower> Player::removeTower(int index) {
    if (index < 0 || index >= (int)towers.size()) return nullptr;
    auto t = std::move(towers[index]);
    towers.erase(towers.begin() + index);
    return t;
}

void Player::takeBaseDamage(int dmg) {
    if (dmg <= 0) return;
    baseHealth -= dmg;
    if (baseHealth < 0) baseHealth = 0;
}

void Player::applyBasePoison(float dps, float duration) {
    poisonDps_ = std::max(poisonDps_, dps);
    poisonTimer_ = std::max(poisonTimer_, duration);
}

void Player::update(float dt) {
    if (poisonTimer_ <= 0.f) {
        poisonDps_ = 0.f;
        poisonCarry_ = 0.f;
        return;
    }

    poisonTimer_ -= dt;
    poisonCarry_ += poisonDps_ * dt;

    int whole = (int)poisonCarry_;
    if (whole > 0) {
        poisonCarry_ -= (float)whole;
        takeBaseDamage(whole);
    }

    if (poisonTimer_ <= 0.f) {
        poisonTimer_ = 0.f;
        poisonDps_ = 0.f;
        poisonCarry_ = 0.f;
    }
}
