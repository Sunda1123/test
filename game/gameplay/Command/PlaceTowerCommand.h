#pragma once
#include "Command.h"

class Player;
class Map;

// "放一座塔"命令：execute = 放塔+扣钱+占格；undo = 退钱+删塔+清格
// 撤销要能"还账"，所以 execute 时必须把现场存下来：
//   costPaid    = 这次扣了多少钱
//   towerIndex  = 放进去后它在 towers 列表第几个（undo 好删对那座）
// 格子坐标由调用方算好传进来（地图不再从 (0,0) 开始画，命令不该猜原点）
class PlaceTowerCommand : public Command {
    Player* player;
    Map* map;
    int col = -1, row = -1;
    float x = 0.f, y = 0.f;
    int costPaid = 0;
    int towerIndex = -1;

public:
    PlaceTowerCommand(Player* p, Map* m, int col, int row, float centerX, float centerY);
    void execute() override;
    void undo() override;
};
