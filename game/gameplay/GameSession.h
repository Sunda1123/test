#pragma once

// ============================================================
//  GameSession —— 一局游戏的"成绩单"
//  场景之间只传 SceneType，传不了结构体；用它当一次性的中转站：
//  GameScene 结束时写、ResultScene 进入时读。
//  （单线程游戏，一个全局结构足够；联机了再换成按房间存。）
// ============================================================
struct GameSession {
    bool victory = false;
    int waveReached = 0;
    int totalWaves = 0;
    int kills = 0;
    int leaked = 0;
    int towersBuilt = 0;
    int goldEarned = 0;
    int baseHealth = 0;
    int maxBaseHealth = 100;
    float duration = 0.f;
};

inline GameSession& gameSession() {
    static GameSession s;
    return s;
}
