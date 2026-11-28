#include "GameApp.h"
#include "UI/TextRenderer.h"
#include "audio/Audio.h"

#include <algorithm>
#include <cstdlib>
#include <string>

namespace {
constexpr double kFixedStep = 1.0 / 60.0;   // 逻辑步长：60Hz
constexpr double kMaxFrameTime = 0.25;      // 一帧最多补 0.25 秒，再长就认栽（防"死亡螺旋"）
constexpr int kMaxStepsPerFrame = 5;        // 一帧最多跑 5 步逻辑

// 用 -mwindows 编译后没有控制台，启动失败必须弹窗，否则玩家只看到"双击没反应"
void fatal(const char* title, const std::string& message) {
    SDL_Log("%s: %s", title, message.c_str());
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, title, message.c_str(), nullptr);
    std::exit(1);
}
} // namespace

GameApp::GameApp(const char* title, int w, int h, int logicalW, int logicalH)
    : logicalW_(logicalW), logicalH_(logicalH) {
    // ⚠️ SDL3 的 SDL_Init 返回 bool（true=成功），不是 SDL2 的 0=成功
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        fatal("I坤塔防 · 启动失败", std::string("SDL 初始化失败：\n") + SDL_GetError());
    }

    window = SDL_CreateWindow(title, w, h,
                              SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);
    if (!window) {
        fatal("I坤塔防 · 启动失败", std::string("窗口创建失败：\n") + SDL_GetError());
    }

    renderer = SDL_CreateRenderer(window, nullptr);
    if (!renderer) {
        fatal("I坤塔防 · 启动失败", std::string("渲染器创建失败：\n") + SDL_GetError());
    }

    // 逻辑分辨率：场景永远按 logicalW×logicalH 画，窗口尺寸变化交给 SDL 等比缩放
    SDL_SetRenderLogicalPresentation(renderer, logicalW_, logicalH_,
                                     SDL_LOGICAL_PRESENTATION_LETTERBOX);
    SDL_SetWindowMinimumSize(window, 640, 448);

    // 垂直同步：能开就开（省电、无撕裂）；开不了就在主循环里小睡
    vsync_ = SDL_SetRenderVSync(renderer, 1);

    // 引擎层服务：程序化音效（没声卡就自动静音，不影响游戏）
    Audio::init();
}

GameApp::~GameApp() {
    // 顺序很重要：文字缓存里的纹理必须先于渲染器销毁
    clearTextCache();
    Audio::shutdown();
    currentScene.reset();          // 场景可能还持有 renderer 相关资源，先让它退场
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
}

void GameApp::run() {
    currentScene = createFirstScene();
    if (!currentScene) {
        SDL_Log("[GameApp] 游戏没有提供启动场景，开不了演。");
        return;
    }
    currentScene->setApp(this);
    currentScene->enter();

    Uint64 freq = SDL_GetPerformanceFrequency();
    Uint64 prev = SDL_GetPerformanceCounter();
    double accumulator = 0.0;

    int fpsFrames = 0;
    double fpsElapsed = 0.0;

    while (running) {
        Uint64 now = SDL_GetPerformanceCounter();
        double frameTime = (double)(now - prev) / (double)freq;
        prev = now;
        if (frameTime > kMaxFrameTime) frameTime = kMaxFrameTime;

        // 1. 事件：引擎取，逐个转成"逻辑坐标"后喂给场景
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_EVENT_QUIT) {
                running = false;
                break;
            }
            // 窗口拉伸后鼠标像素坐标 ≠ 逻辑坐标，必须转换，否则点击全偏
            SDL_ConvertEventToRenderCoordinates(renderer, &e);
            if (currentScene) currentScene->processEvents(e);
        }

        // 2. 固定步长逻辑：累积到够一步就跑一步（最多补 5 步）
        accumulator += frameTime;
        int steps = 0;
        while (accumulator >= kFixedStep && steps < kMaxStepsPerFrame && running) {
            if (currentScene) currentScene->update((float)kFixedStep);
            accumulator -= kFixedStep;
            ++steps;
            if (pendingScene) break;   // 这一帧已经决定换场，剩下的逻辑步留给新场景
        }
        if (accumulator > kFixedStep * kMaxStepsPerFrame) accumulator = 0.0;   // 认栽，别追了

        // 3. 换场：逻辑跑完、渲染之前，是唯一安全点
        if (pendingScene) {
            SceneType next = *pendingScene;
            pendingScene.reset();
            switchScene(next);
        }

        // 4. 渲染
        if (currentScene) currentScene->render(renderer);

        // 5. FPS 统计（每 0.5 秒刷新一次，避免数字乱跳）
        ++fpsFrames;
        fpsElapsed += frameTime;
        if (fpsElapsed >= 0.5) {
            fps_ = (float)(fpsFrames / fpsElapsed);
            fpsFrames = 0;
            fpsElapsed = 0.0;
        }

        if (!vsync_) SDL_Delay(1);
    }

    if (currentScene) currentScene->exit();
}

bool GameApp::switchScene(SceneType type) {
    std::unique_ptr<Scene> next = createScene(type);
    if (!next) {
        // 没报名的场景：游戏层返回空。保留当前场景，别把玩家踢到黑屏
        SDL_Log("[GameApp] 场景 %d 创建失败（可能还没做/没报名），留在当前场景。", (int)type);
        return false;
    }
    if (currentScene) currentScene->exit();
    currentScene = std::move(next);
    currentScene->setApp(this);
    currentScene->enter();
    return true;
}

void GameApp::requestSceneChange(SceneType type) {
    pendingScene = type;
}

void GameApp::setFullscreen(bool on) {
    fullscreen_ = on;
    SDL_SetWindowFullscreen(window, on);
    SDL_SyncWindow(window);
}
