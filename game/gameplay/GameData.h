#pragma once
#include <string>

// ============================================================
//  GameData —— 本地存档（战绩 + 设置）
//  存在 exe 旁边的 save.json；读写失败就静默用默认值（比如目录只读），
//  存档坏了也不影响开游戏。
// ============================================================
struct RecordData {
    int bestWave = 0;       // 历史最高到达波次
    int bestKills = 0;      // 单局最多杀怪
    int victories = 0;      // 通关次数
    int defeats = 0;        // 失败次数
    float bestTime = 0.f;   // 最快通关用时（秒，0=还没通关过）
};

struct SettingsData {
    bool fullscreen = false;
    bool screenShake = true;
    bool showFps = false;
    float volume = 0.7f;
};

RecordData& records();
SettingsData& settings();

void saveGameData();          // 两个都存
void saveRecords();
void saveSettings();
void reloadGameData();        // 测试/重新读盘用
