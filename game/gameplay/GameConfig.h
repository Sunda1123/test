#pragma once

// ============================================================
//  GameConfig —— 所有"能被策划拍脑袋改"的数字集中放这里
//  以前金币/血量/价格散落在 Player、各塔构造函数、GameScene 里，
//  调一个数值要翻五个文件；现在先来这里看一眼。
// ============================================================
namespace cfg {

// 逻辑分辨率（窗口缩放到多少都按这个坐标画）
constexpr int LOGICAL_W = 1000;
constexpr int LOGICAL_H = 700;

// 开局资源
constexpr int START_GOLD = 320;
constexpr int START_BASE_HP = 100;

// 关卡节奏
constexpr int TOTAL_WAVES = 12;
constexpr float FIRST_WAVE_COUNTDOWN = 12.f;   // 开局给玩家布防时间
constexpr float WAVE_CLEAR_COUNTDOWN = 5.f;    // 清完一波后，下一波的倒计时
constexpr float EARLY_CALL_BONUS_PER_SEC = 3.f;// 提前叫波，每省 1 秒奖励 3 金币

// 塔
constexpr int MAX_LEVEL = 5;
constexpr float SELL_REFUND = 0.7f;            // 出售返还 70% 总投入
constexpr int MAX_TOWERS = 48;

// 怪
constexpr int MAX_MONSTERS = 160;

} // namespace cfg
