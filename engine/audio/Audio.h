#pragma once

// ============================================================
//  Audio —— engine 层"程序化音效"（不依赖任何音频素材）
//
//  做法：SDL3 打开一个 48kHz / 单声道 / float32 的回调音频流，
//  回调里实时合成正弦/方波/三角波/噪声，混音后塞回给 SDL。
//  好处：零素材、零第三方库；坏处：只能做 blip 级别的音效（够用）。
//
//  ⚠️ 没有声卡 / 初始化失败时整个模块自动变"哑巴"，游戏照常跑。
// ============================================================

enum class Sfx {
    Click,
    Place,
    Upgrade,
    Sell,
    ShootArrow,
    ShootCannon,
    ShootMagic,
    ShootIce,
    ShootTar,
    Hit,
    Leak,
    Wave,
    Victory,
    Defeat,
};

class Audio {
public:
    static bool init();          // 引擎开机时调；失败返回 false（静音模式）
    static void shutdown();      // 引擎关机时调
    static bool isReady();

    static void play(Sfx sfx, float volumeScale = 1.f);
    static void setVolume(float v);   // 0~1，设置界面用
    static float getVolume();
};
