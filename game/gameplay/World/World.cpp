#include "World.h"
#include "../GameConfig.h"

#include <algorithm>
#include <utility>

bool World::loadMap(const std::string& filepath) {
    return map.loadFromJson(filepath);
}

SDL_FPoint World::getSpawnPoint() const {
    if (map.getPath().empty()) return {0, 0};
    return map.getPath().front();
}

void World::emit(WorldEventType type, SDL_FPoint pos, int value,
                 MonsterType monster, int wave, TowerType tower) {
    events_.push_back(WorldEvent{type, pos, value, monster, wave, tower});
}

void World::update(float dt) {
    elapsed_ += dt;
    if (!map.getPath().empty()) {
        SDL_FPoint spawn = map.getPath().front();

        // 1. 出怪
        int started = waves.update(dt, player, spawn);
        if (started > 0) emit(WorldEventType::WaveStarted, spawn, 0, MonsterType::ORDINARY, started);

        // 2. 基地中毒结算（毒怪漏过来的持续伤害）
        player.update(dt);

        // 3. 怪沿路走（内部先结算灼烧/减速）
        for (auto& m : player.monsters) {
            m->update(dt, map.getPath());
        }

        // 4. 塔干活：攻击塔打怪、金库产钱（多态行为）
        for (auto& t : player.towers) {
            bool ready = t->canFire();
            t->act(player, dt);
            // 冷却本来就好了 + 冒了炮口火光 = 这一帧真的开火了（金库产钱也算）
            if (ready && t->getMuzzleFlash() > 0.05f)
                emit(WorldEventType::TowerFired, t->getPos(), 0, MonsterType::ORDINARY, 0,
                     t->getType());
        }

        // 5. 子弹飞 + 命中检测（返回值=这一帧是否命中，用于放火花）
        for (auto& b : player.bullets) {
            bool hit = b->update(dt, player.monsters);
            if (hit) emit(WorldEventType::BulletHit, b->getPos());
        }

        // 6. 清理：先判死亡（给钱+留遗产），再判漏怪（扣血+可能下毒）
        std::vector<std::unique_ptr<Monster>> reinforcements;
        for (int i = (int)player.monsters.size() - 1; i >= 0; --i) {
            Monster* m = player.monsters[i].get();

            if (m->getHp() <= 0.f) {
                emit(WorldEventType::MonsterKilled, m->getPos(), m->getRewardGold(), m->getType());
                player.addGold(m->getRewardGold());
                player.registerKill();
                m->onDeath(reinforcements);   // 分裂怪在这里"留种"
                player.monsters.erase(player.monsters.begin() + i);
                continue;
            }

            if (m->hasReachedEnd(map.getPath())) {
                emit(WorldEventType::MonsterLeaked, m->getPos(), m->getLeakDamage(), m->getType());
                player.takeBaseDamage(m->getLeakDamage());
                player.registerLeak();
                if (m->getLeakPoisonDps() > 0.f)
                    player.applyBasePoison(m->getLeakPoisonDps(), m->getLeakPoisonTime());
                player.monsters.erase(player.monsters.begin() + i);
            }
        }

        // 7. 分裂出来的小怪统一入场（不在遍历中改 vector，避免迭代器失效）
        for (auto& m : reinforcements) player.addMonster(std::move(m));

        // 8. 清理死子弹
        for (int i = (int)player.bullets.size() - 1; i >= 0; --i) {
            if (player.bullets[i]->isDead())
                player.bullets.erase(player.bullets.begin() + i);
        }

        // 9. 胜负
        if (!victory_ && waves.allSpawned() && player.monsters.empty()) {
            victory_ = true;
            emit(WorldEventType::Victory, map.getPath().back());
        }
        if (!victory_ && player.getBaseHealth() <= 0) {
            if (!defeatEmitted_) {
                defeatEmitted_ = true;
                emit(WorldEventType::Defeat, map.getPath().back());
            }
        }
    }
}

std::vector<WorldEvent> World::consumeEvents() {
    std::vector<WorldEvent> out;
    out.swap(events_);
    return out;
}
