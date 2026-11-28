#pragma once
#include <memory>
#include <vector>

#include "../Map/Map.h"
#include "../Tower/Tower.h"
#include "../Tower/TowerFactory.h"
#include "../Monster/Monster.h"
#include "../Bullet/Bullet.h"

// ============================================================
//  Player（v2）
//  · 怪也改成 unique_ptr（以前裸 new/delete，分裂怪一多就容易漏/野指针）
//  · 加了战绩统计（杀怪/漏怪/赚了多少），结算界面要用
//  · 基地中毒：毒怪漏过来不是一次性扣血，而是挂 5 秒持续伤害
//  · 放塔/加钱/扣血仍然全走封装接口，外面改不了私有数值
// ============================================================
class Player {
private:
    int initialGold = 0;
    int gold = 0;
    int maxBaseHealth = 0;
    int baseHealth = 0;
    TowerType towerType = TowerType::Arrow;

    // 基地中毒
    float poisonDps_ = 0.f;
    float poisonTimer_ = 0.f;
    float poisonCarry_ = 0.f;   // 小数伤害累计器（血量是 int）

    // 战绩
    int kills_ = 0;
    int leaked_ = 0;
    int towersBuilt_ = 0;
    int goldEarned_ = 0;

    void initStats();

public:
    Player();
    ~Player() = default;   // 全是 unique_ptr，RAII 自动收尾

    std::vector<std::unique_ptr<Tower>> towers;
    std::vector<std::unique_ptr<Monster>> monsters;
    std::vector<std::unique_ptr<Bullet>> bullets;

    // 经济 / 建造
    int placeTower(float x, float y);                      // 成功返回花费，失败 0
    int getTowerCost() const;                              // 当前选中塔的建造价
    void addGold(int amount);                              // 正数=赚到（计入战绩）
    void addGoldRaw(int amount);                           // 退款/撤销（不计入战绩）

    // 怪（波次生成 / 分裂怪生小怪）
    // hpMul/speedMul：波次难度缩放（同一套怪物数值，后期波次整体变强）
    Monster* spawnMonster(MonsterType type, float x, float y,
                          float hpMul = 1.f, float speedMul = 1.f);
    void addMonster(std::unique_ptr<Monster> monster);

    // 基地
    void update(float dt);                                 // 中毒结算
    void takeBaseDamage(int dmg);
    void applyBasePoison(float dps, float duration);
    bool isBasePoisoned() const { return poisonTimer_ > 0.f; }
    float getPoisonTimeLeft() const { return poisonTimer_; }

    // 查询
    int getInitialGold() const { return initialGold; }
    int getGold() const { return gold; }
    int getMaxBaseHealth() const { return maxBaseHealth; }
    int getBaseHealth() const { return baseHealth; }
    float getBaseHealthRatio() const {
        return maxBaseHealth > 0 ? (float)baseHealth / (float)maxBaseHealth : 0.f;
    }
    void setTowerType(TowerType t) { towerType = t; }
    TowerType getTowerType() const { return towerType; }

    int getTowerCount() const { return (int)towers.size(); }
    Tower* getTower(int index) {
        return (index >= 0 && index < (int)towers.size()) ? towers[index].get() : nullptr;
    }
    std::unique_ptr<Tower> removeTower(int index);   // 交出所有权（出售/撤销用）

    int getKills() const { return kills_; }
    int getLeaked() const { return leaked_; }
    int getTowersBuilt() const { return towersBuilt_; }
    int getGoldEarned() const { return goldEarned_; }
    void registerKill() { ++kills_; }
    void registerLeak() { ++leaked_; }
};
