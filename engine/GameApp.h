#pragma once
#include <SDL3/SDL.h>
#include <memory>     // unique_ptr
#include <optional>   // 抽屉：可能有值、可能没有
#include "Scene.h"

// ============================================================
//  引擎"应用"基类：窗口 + 渲染器 + 主循环（发令枪）—— 跟"是啥游戏"无关
//
//  v2 的三件大事：
//   1. 真·时间步长：不再每帧 update(0.016)，改成"固定 1/60 逻辑步 + 累加器"
//      —— 卡顿时补步数，逻辑不会变慢；掉帧时也不会一步跨太远穿模。
//   2. 逻辑分辨率 + letterbox：游戏一律按 1000x700 画，窗口随便拉，
//      SDL 自动等比缩放加黑边；鼠标坐标由引擎转换成逻辑坐标再交给场景。
//   3. 生命周期收口：音频、文字纹理缓存都在这里统一初始化/释放。
// ============================================================

class GameApp {
public:
    GameApp(const char* title, int w, int h, int logicalW = 1000, int logicalH = 700);
    virtual ~GameApp();

    void run();                                   // 主循环
    void requestSceneChange(SceneType type);      // 场景申请换场（帧末统一执行）
    void quit() { running = false; }              // 请求退出（主菜单"退出游戏"用）

    void setFullscreen(bool on);
    bool isFullscreen() const { return fullscreen_; }
    float getFps() const { return fps_; }
    int getLogicalWidth() const { return logicalW_; }
    int getLogicalHeight() const { return logicalH_; }

protected:
    SDL_Window*   window = nullptr;
    SDL_Renderer* renderer = nullptr;
    bool running = true;
    std::unique_ptr<Scene> currentScene;
    std::optional<SceneType> pendingScene;

    // 引擎给游戏留的洞（纯虚契约）：第一个场景是谁 / SceneType 对应哪个场景
    virtual std::unique_ptr<Scene> createFirstScene() = 0;
    virtual std::unique_ptr<Scene> createScene(SceneType type) = 0;

private:
    int logicalW_ = 1000;
    int logicalH_ = 700;
    bool fullscreen_ = false;
    bool vsync_ = false;
    float fps_ = 60.f;

    bool switchScene(SceneType type);   // 真正执行换场；失败返回 false
};
