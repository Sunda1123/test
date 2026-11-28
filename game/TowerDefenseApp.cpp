#include "TowerDefenseApp.h"
#include "../engine/SceneRegistry.h"
#include "../engine/audio/Audio.h"
#include "gameplay/GameConfig.h"
#include "gameplay/GameData.h"

TowerDefenseApp::TowerDefenseApp()
    : GameApp("I坤塔防", cfg::LOGICAL_W, cfg::LOGICAL_H, cfg::LOGICAL_W, cfg::LOGICAL_H) {
    // 读档里的设置：全屏 + 音量（读不到就用默认值）
    if (settings().fullscreen) setFullscreen(true);
    Audio::setVolume(settings().volume);
}

std::unique_ptr<Scene> TowerDefenseApp::createFirstScene() {
    return SceneRegistry::create(SceneType::MainMenu);
}

std::unique_ptr<Scene> TowerDefenseApp::createScene(SceneType type) {
    return SceneRegistry::create(type);
}
