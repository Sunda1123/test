// ============================================================
//  gameplay_tests —— 不打开窗口的逻辑测试
//  覆盖：读图校验 / 工厂 / 经济 / 战斗 / 漏怪 / 分裂 / 溅射 / 穿透
//        / 减速 / 灼烧 / 基地中毒 / 波次 / 升级
//  用法：tests.exe [map.json]      退出码 0 = 全过
// ============================================================
#include "../game/gameplay/World/World.h"
#include "../game/gameplay/Wave/WaveManager.h"
#include "../game/gameplay/Tower/TowerFactory.h"
#include "../game/gameplay/Monster/MonsterFactory.h"
#include "../game/gameplay/Bullet/CannonBullet.h"
#include "../game/gameplay/Bullet/MagicBullet.h"
#include "../game/gameplay/Command/PlaceTowerCommand.h"

#include <cmath>
#include <cstdio>
#include <fstream>
#include <memory>
#include <string>
#include <vector>

static int g_checks = 0;
static int g_failures = 0;

#define CHECK(cond)                                                              \
    do {                                                                         \
        ++g_checks;                                                              \
        if (!(cond)) {                                                           \
            std::printf("  [FAIL] %s:%d  %s\n", __FILE__, __LINE__, #cond);      \
            ++g_failures;                                                        \
        }                                                                        \
    } while (0)

#define CHECK_NEAR(a, b, eps)                                                    \
    do {                                                                         \
        ++g_checks;                                                              \
        double va = (a), vb = (b);                                               \
        if (std::fabs(va - vb) > (eps)) {                                        \
            std::printf("  [FAIL] %s:%d  %s=%.3f != %.3f\n", __FILE__, __LINE__, \
                        #a, va, vb);                                             \
            ++g_failures;                                                        \
        }                                                                        \
    } while (0)

static const char* kMapPath = "../game/data/filepath.json";

static void testMap() {
    std::printf("[map]\n");
    Map m;
    CHECK(m.loadFromJson(kMapPath));
    CHECK(m.getWidth() == 10);
    CHECK(m.getHeight() == 8);
    CHECK(m.getTileSize() == 60);
    CHECK(m.getPath().size() == 16);
    CHECK(m.isBuildable(4, 3));
    CHECK(!m.isBuildable(7, 3));       // 路径格不能建
    CHECK(!m.isBuildable(-1, 0));
    CHECK(m.isInside(9, 7));
    CHECK(!m.isInside(10, 7));
    CHECK(m.getTileType(2, 0) == TileType::SPAWN);
    CHECK(m.getTileType(2, 5) == TileType::BASE);

    CHECK(m.occupy(4, 3));
    CHECK(m.isOccupied(4, 3));
    CHECK(!m.occupy(4, 3));           // 已占不能再占
    CHECK(m.release(4, 3));
    CHECK(!m.isOccupied(4, 3));

    // 坏图：行数不匹配必须被拒绝，而不是越界崩
    {
        std::ofstream f("bad_map_test.json");
        f << R"({"width":2,"height":2,"tileSize":60,
                 "tiles":[[1,1],[1]],"path":[[0,0]]})";
        f.close();
        Map bad;
        CHECK(!bad.loadFromJson("bad_map_test.json"));
        std::remove("bad_map_test.json");
    }
    {
        std::ofstream f("bad_map_test2.json");
        f << R"({"width":2,"height":2,"tileSize":60,
                 "tiles":[[3,1],[1,4]],"path":[[0,0],[9,9]]})";
        f.close();
        Map bad;
        CHECK(!bad.loadFromJson("bad_map_test2.json"));
        std::remove("bad_map_test2.json");
    }
}

static void testFactories() {
    std::printf("[factories]\n");
    const TowerType towers[6] = {TowerType::Arrow, TowerType::Cannon, TowerType::Magic,
                                 TowerType::Ice, TowerType::Tar, TowerType::Gold};
    const int costs[6] = {60, 110, 140, 90, 120, 150};
    for (int i = 0; i < 6; ++i) {
        CHECK(TowerFactory::costOf(towers[i]) == costs[i]);
        if (towers[i] == TowerType::Gold)
            CHECK_NEAR(TowerFactory::rangeOf(towers[i]), 0.f, 0.01f);   // 金库不攻击
        else
            CHECK(TowerFactory::rangeOf(towers[i]) > 0.f);
        CHECK(std::string(towerName(towers[i])).size() > 0);
    }

    const MonsterType monsters[7] = {MonsterType::ORDINARY, MonsterType::TANK,
                                     MonsterType::FAST, MonsterType::SPLIT,
                                     MonsterType::BOM, MonsterType::POISON,
                                     MonsterType::BOSS};
    for (MonsterType t : monsters) {
        auto m = MonsterFactory::create(t, 10.f, 20.f);
        CHECK(m != nullptr);
        CHECK(m && m->getHp() > 0.f);
        CHECK(m && m->getRadius() > 0.f);
        CHECK(std::string(monsterName(t)) != "未知");
    }
}

static void testEconomy() {
    std::printf("[economy]\n");
    Player p;
    CHECK(p.getGold() == 320);
    CHECK(p.getBaseHealth() == 100);

    p.setTowerType(TowerType::Arrow);
    int cost = p.placeTower(100.f, 100.f);
    CHECK(cost == 60);
    CHECK(p.getGold() == 260);
    CHECK(p.getTowerCount() == 1);

    // 钱不够：把金币花到 0 再放塔
    p.addGoldRaw(-p.getGold());
    CHECK(p.placeTower(200.f, 200.f) == 0);
    CHECK(p.getTowerCount() == 1);

    p.addGoldRaw(500);
    Tower* t = p.getTower(0);
    CHECK(t != nullptr);
    int beforeDmg = (int)t->getDamage();
    t->upgrade();
    CHECK(t->getLevel() == 2);
    CHECK((int)t->getDamage() > beforeDmg);
    CHECK(t->getInvested() == 120);      // 60 建造 + 60 升级
    CHECK(t->getSellValue() == 84);      // 70%

    // 出售后所有权交出来
    auto sold = p.removeTower(0);
    CHECK(sold != nullptr);
    CHECK(p.getTowerCount() == 0);
}

static void testCommandUndo() {
    std::printf("[command undo]\n");
    Player p;
    Map m;
    CHECK(m.loadFromJson(kMapPath));
    p.setTowerType(TowerType::Arrow);

    int goldBefore = p.getGold();
    PlaceTowerCommand cmd(&p, &m, 4, 3, 270.f, 210.f);
    cmd.execute();
    CHECK(p.getTowerCount() == 1);
    CHECK(m.isOccupied(4, 3));
    CHECK(p.getGold() == goldBefore - 60);

    cmd.undo();
    CHECK(p.getTowerCount() == 0);
    CHECK(!m.isOccupied(4, 3));
    CHECK(p.getGold() == goldBefore);
}

static void testCombat() {
    std::printf("[combat]\n");
    World w;
    CHECK(w.loadMap(kMapPath));
    w.player.setTowerType(TowerType::Arrow);
    w.player.placeTower(510.f, 210.f);   // (8,3)，紧贴竖直路段

    // 手动放一只普通怪，先别让波次干扰（前 12 秒波次不会开）
    w.player.spawnMonster(MonsterType::ORDINARY, w.getSpawnPoint().x, w.getSpawnPoint().y);
    CHECK(w.getAliveCount() == 1);

    bool damaged = false;
    for (int i = 0; i < 60 * 10; ++i) {
        w.update(1.f / 60.f);
        if (!w.player.monsters.empty() && w.player.monsters[0]->getHp() < 90.f) damaged = true;
    }
    CHECK(damaged);
    CHECK(w.player.getKills() >= 1);
    CHECK(w.player.getBaseHealth() == 100);   // 这只不该漏
}

static void testLeakOnce() {
    std::printf("[leak once]\n");
    World w;
    CHECK(w.loadMap(kMapPath));
    w.player.spawnMonster(MonsterType::TANK, 150.f, 330.f);
    w.player.monsters[0]->setWaypoint((int)w.map.getPath().size());
    CHECK(w.player.monsters[0]->hasReachedEnd(w.map.getPath()));

    w.update(1.f / 60.f);
    CHECK(w.player.getBaseHealth() == 97);   // 坦克漏怪 = 3
    CHECK(w.player.getLeaked() == 1);
    CHECK(w.getAliveCount() == 0);

    w.update(1.f / 60.f);
    CHECK(w.player.getBaseHealth() == 97);   // 只扣一次，旧代码会每帧扣
    CHECK(w.player.getLeaked() == 1);
}

static void testSplit() {
    std::printf("[split]\n");
    World w;
    CHECK(w.loadMap(kMapPath));
    w.player.spawnMonster(MonsterType::SPLIT, 450.f, 210.f);
    CHECK(w.getAliveCount() == 1);
    w.player.monsters[0]->takeDamage(9999.f);

    w.update(1.f / 60.f);
    CHECK(w.getAliveCount() == 2);                    // 裂成两只
    CHECK(w.player.monsters[0]->getType() == MonsterType::SPLIT);
    CHECK_NEAR(w.player.monsters[0]->getHp(), 28.f, 0.01f);

    // 小怪不再分裂
    for (auto& m : w.player.monsters) m->takeDamage(9999.f);
    w.update(1.f / 60.f);
    CHECK(w.getAliveCount() == 0);
}

static std::vector<std::unique_ptr<Monster>> makeMonsters(const std::vector<SDL_FPoint>& pos,
                                                           MonsterType type) {
    std::vector<std::unique_ptr<Monster>> out;
    for (auto p : pos) out.push_back(MonsterFactory::create(type, p.x, p.y));
    return out;
}

static void testCannonSplash() {
    std::printf("[cannon splash]\n");
    auto monsters = makeMonsters({{10.f, 0.f}, {30.f, 0.f}}, MonsterType::ORDINARY);
    CannonBullet b({0.f, 0.f}, {1.f, 0.f}, 50.f, 50.f, 0.6f);
    b.update(0.01f, monsters);   // 一帧内打到第一只
    CHECK_NEAR(monsters[0]->getHp(), 40.f, 0.01f);   // 主目标 50（普通怪 90 血）
    CHECK_NEAR(monsters[1]->getHp(), 60.f, 0.01f);   // 溅射 30
}

static void testMagicPierce() {
    std::printf("[magic pierce]\n");
    auto monsters = makeMonsters({{12.f, 0.f}, {24.f, 0.f}}, MonsterType::ORDINARY);
    MagicBullet b({0.f, 0.f}, {1.f, 0.f}, 30.f);
    b.update(0.02f, monsters);   // 穿透两个
    CHECK_NEAR(monsters[0]->getHp(), 60.f, 0.01f);
    CHECK_NEAR(monsters[1]->getHp(), 60.f, 0.01f);
}

static void testStatusEffects() {
    std::printf("[status effects]\n");
    auto m = MonsterFactory::create(MonsterType::ORDINARY, 0.f, 0.f);
    CHECK(m != nullptr);
    float base = m->getSpeed();
    m->applySlow(0.55f, 1.f);
    CHECK(m->getSpeed() < base);
    CHECK(m->isSlowed());
    m->update(1.1f, {});
    CHECK(!m->isSlowed());
    CHECK_NEAR(m->getSpeed(), base, 0.01f);

    m->applyDot(10.f, 1.f);
    CHECK(m->isBurning());
    m->update(0.5f, {});
    CHECK(m->getHp() < m->getMaxHp());
}

static void testBasePoison() {
    std::printf("[base poison]\n");
    Player p;
    p.applyBasePoison(3.f, 1.f);
    CHECK(p.isBasePoisoned());
    p.update(1.0f);
    CHECK(p.getBaseHealth() == 97);
    CHECK(!p.isBasePoisoned());
    p.update(1.0f);
    CHECK(p.getBaseHealth() == 97);
}

static void testGoldTower() {
    std::printf("[gold tower]\n");
    Player p;
    auto t = TowerFactory::create(TowerType::Gold, 100.f, 100.f);
    CHECK(t != nullptr);
    int before = p.getGold();
    t->act(p, 2.3f);
    CHECK(p.getGold() == before + 15);
}

static void testWaves() {
    std::printf("[waves]\n");
    Player p;
    WaveManager wm;
    CHECK(wm.getTotalWaves() == 12);
    CHECK(!wm.isSpawning());
    CHECK(wm.getWaveNumber() == 1);

    SDL_FPoint spawn{150.f, 30.f};
    int started = 0;
    for (int i = 0; i < 60 * 13 && started == 0; ++i)
        started = wm.update(1.f / 60.f, p, spawn);   // 一小步一小步走到第一波

    CHECK(started == 1);
    CHECK(wm.isSpawning());
    CHECK((int)p.monsters.size() == 1);
    CHECK(wm.describeNextWave().find("普通怪") != std::string::npos);

    // 出怪途中不能"提前叫下一波"
    CHECK(!wm.callNextWave(p, spawn));

    // 开局倒计时阶段可以提前叫波，并按剩余秒数给奖励
    WaveManager wm2;
    Player p2;
    CHECK(wm2.callNextWave(p2, spawn));
    CHECK(wm2.getEarlyCallBonus() > 0);
    CHECK(wm2.isSpawning());
    wm2.update(1.f / 60.f, p2, spawn);
    CHECK((int)p2.monsters.size() == 1);
}

static void testFullGameVictory() {
    std::printf("[full game]\n");
    World w;
    CHECK(w.loadMap(kMapPath));
    w.player.setTowerType(TowerType::Arrow);

    // 模拟一个"有钱就补塔"的普通玩家：沿路一圈建造点
    const std::vector<SDL_FPoint> spots = {
        {270, 90},  {330, 90},  {390, 90},  {510, 90},  {570, 90},
        {270, 150}, {510, 150}, {270, 210}, {510, 210}, {570, 210},
        {270, 270}, {510, 270}, {270, 330}, {330, 330}, {390, 330}, {510, 330},
    };
    size_t nextSpot = 0;

    bool defeated = false;
    for (int i = 0; i < 60 * 300; ++i) {
        if (nextSpot < spots.size() && w.player.getGold() >= w.player.getTowerCost()) {
            if (w.player.placeTower(spots[nextSpot].x, spots[nextSpot].y) > 0) ++nextSpot;
        }
        w.update(1.f / 60.f);
        if (w.isDefeat()) { defeated = true; break; }
        if (w.isVictory()) break;
    }

    CHECK(!defeated);
    CHECK(w.isVictory());
    CHECK(w.player.getBaseHealth() > 0);
    CHECK(w.player.getKills() > 50);
}

int main(int argc, char** argv) {
    if (argc > 1) kMapPath = argv[1];

    std::printf("=== gameplay tests ===\n");
    testMap();
    testFactories();
    testEconomy();
    testCommandUndo();
    testCombat();
    testLeakOnce();
    testSplit();
    testCannonSplash();
    testMagicPierce();
    testStatusEffects();
    testBasePoison();
    testGoldTower();
    testWaves();
    testFullGameVictory();

    std::printf("\n%d checks, %d failure(s)\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
