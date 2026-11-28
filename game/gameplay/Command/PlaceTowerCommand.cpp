#include "PlaceTowerCommand.h"
#include "../Player/Player.h"
#include "../Map/Map.h"

#include <utility>

PlaceTowerCommand::PlaceTowerCommand(Player* p, Map* m, int col, int row,
                                     float centerX, float centerY)
    : player(p), map(m), col(col), row(row), x(centerX), y(centerY) {}

void PlaceTowerCommand::execute() {
    if (!player || !map) return;
    if (!map->isBuildable(col, row)) return;

    int cost = player->placeTower(x, y);
    if (cost <= 0) return;

    costPaid = cost;
    towerIndex = player->getTowerCount() - 1;

    if (!map->occupy(col, row)) {
        // 理论上进不来（前面查过），真出问题就回滚，别留一座"不占格"的幽灵塔
        player->removeTower(towerIndex);
        player->addGoldRaw(costPaid);
        costPaid = 0;
        towerIndex = -1;
    }
}

void PlaceTowerCommand::undo() {
    if (!player || !map) return;
    if (costPaid > 0) {
        player->addGoldRaw(costPaid);   // 退款不计入"赚到的钱"战绩
        costPaid = 0;
    }
    if (towerIndex >= 0 && towerIndex < player->getTowerCount()) {
        player->removeTower(towerIndex);   // 交出所有权后立刻销毁
    }
    towerIndex = -1;
    map->release(col, row);
}
