#pragma once
#include "../engine/GameApp.h"
#include <memory>

// 塔防的"应用程序"：继承引擎壳，只多回答两个问题：
//   1. 第一个场景是谁
//   2. SceneType 对应哪个具体场景
// 引擎那边只认识抽象的 Scene，具体场景的映射规则留在游戏层。
class TowerDefenseApp : public GameApp {
public:
    TowerDefenseApp();

protected:
    std::unique_ptr<Scene> createFirstScene() override;
    std::unique_ptr<Scene> createScene(SceneType type) override;
};
