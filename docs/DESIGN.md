# 设计笔记 · I坤塔防 v2

这份文档只讲"为什么这么拆"，代码级细节在各文件的注释里。

---

## 1. 一次主循环发生了什么

```text
GameApp::run()
  ├─ SDL_PollEvent
  │    ├─ SDL_EVENT_QUIT        → running = false
  │    └─ 其它事件
  │         ├─ SDL_ConvertEventToRenderCoordinates()   // 窗口像素 → 1000×700 逻辑坐标
  │         └─ currentScene->processEvents(e)
  │
  ├─ accumulator += frameTime
  │    while accumulator >= 1/60 and steps < 5:
  │         currentScene->update(1/60)
  │         accumulator -= 1/60
  │
  ├─ if (pendingScene) switchScene()    // 场景切换的唯一安全点
  │
  ├─ currentScene->render(renderer)
  ├─ FPS 统计
  └─ vsync 没开就 SDL_Delay(1)
```

三个关键点：

1. **固定步长**：逻辑永远是 1/60 秒一步。`2×` 倍速是每帧多跑一步，而不是把 `dt` 乘 2；这样碰撞半径、减速叠层、灼烧时间都不会因为倍速失真。
2. **事件坐标转换**：逻辑分辨率是 1000×700，窗口可以被拉到任意大小，SDL 的 letterbox 会缩放画面。鼠标事件必须先被引擎转换成逻辑坐标，否则缩放后所有点击都偏。
3. **场景切换只在帧末**：`Scene::requestSceneChange()` 只是把 `SceneType` 放进 `pendingScene`。绝不能在场景自己的 `update()` 里 delete 自己。

---

## 2. 三层职责

```text
┌──────────────────────────────────────────────┐
│ engine/GameApp      窗口、渲染器、主循环、时间步   │
│ engine/Scene        场景契约（enter/exit/update）│
│ engine/UI、fx、audio 通用能力                    │
└───────────────────────▲──────────────────────┘
                        │ game 依赖 engine
┌───────────────────────┴──────────────────────┐
│ game/UI/GameScene      输入、布局、把事件翻译成表现 │
│ game/gameplay/World    玩法调度（不认识 SDL 渲染） │
│ Map/Player/Wave/Tower/Monster/Bullet             │
└──────────────────────────────────────────────┘
```

- `World::update()` 只改玩法状态，产出 `WorldEvent`。
- `GameScene` 消费事件，决定粒子、飘字、音效、震屏。
- 这样以后加联机回放/观战，`World` 的事件流可以直接复用，不依赖任何画面。

---

## 3. 事件流

```cpp
enum class WorldEventType {
    BulletHit,      // 子弹命中 → 火花
    MonsterKilled,  // 杀怪 → 赏金飘字 + 爆点
    MonsterLeaked,  // 漏怪 → 扣血 + 红屏 + 震屏 + 音效
    WaveStarted,    // 新一波 → 横幅 + 号角
    TowerFired,     // 塔开火/金库产钱 → 对应音效
    Victory,        // 通关
    Defeat,         // 基地失守
};
```

`World` 每个固定步都可能产生事件；`GameScene::update()` 在每次 `world.update()` 后立即 `consumeEvents()`，避免事件堆积。

---

## 4. 所有权

| 对象 | 所有者 | 说明 |
|---|---|---|
| `Tower` | `Player::towers`：`vector<unique_ptr<Tower>>` | 出售/撤销时移出并销毁 |
| `Monster` | `Player::monsters`：`vector<unique_ptr<Monster>>` | v2 从裸指针改过来；分裂怪生的孩子通过临时 `reinforcements` 延迟插入 |
| `Bullet` | `Player::bullets`：`vector<unique_ptr<Bullet>>` | 命中/寿命结束标记 dead，World 倒序清理 |
| `Command` | `GameScene::history`：`vector<unique_ptr<Command>>` | 撤销栈；出售会清空（索引会失效） |
| `Scene` | `GameApp::currentScene` | 切换时旧场景自然析构 |

注意两个容易踩的点：

- 分裂怪的 `onDeath()` 不能直接往 `player.monsters` 里 push：此时 World 正在倒序遍历并 erase，push 可能触发扩容让迭代器失效。正确做法是先塞进临时 vector，清理循环结束后再统一入场。
- `Bullet` 的"已命中目标"列表存的是怪物 **id** 而不是裸指针：怪物可能在子弹存活期间被删除，存 id 不会悬空。

---

## 5. 自注册工厂与链接器的坑

塔/怪都在自己的 `.cpp` 末尾报名：

```cpp
static bool arrowRegistered = [] {
    TowerFactory::registerTower(TowerType::Arrow,
        [](float x, float y) { return std::make_unique<ArrowTower>(x, y); });
    return true;
}();
```

这要求目标文件**一定被链接进最终 exe**。如果把它们打成静态库：

- `TowerFactory.cpp` 因为被场景直接引用，会被链接进来；
- `ArrowTower.cpp` 没有任何外部符号被引用，链接器会整个 `.o` 丢掉；
- 结果就是运行时"塔造不出来 / 怪不出现"，而且**不报任何错**。

CMake 里因此使用 `OBJECT` 库，把所有 `.o` 原样带进可执行文件；`build.bat` 则显式列出全部 `.cpp`。这是这个项目最值得记住的工程坑之一。

---

## 6. 渲染分层

```text
[底] 背景色
     ├─ 地图静态层（格子/路径/可建造点）
     ├─ 地图装饰（流动箭头、出生传送门、基地、受击红圈）
     ├─ 塔（底座 + 类型图形 + 等级点 + 射程圈）
     ├─ 怪（身体 + 朝向眼睛 + 血条 + 状态圈）
     ├─ 子弹（拖尾 + 光晕 + 核心）
     ├─ 放置预览（绿/红格 + 射程 + 半透明塔）
     ├─ 粒子
     ├─ 飘字
     ├─ 顶栏 / 右侧商店 / 底部检视栏
     ├─ 波次横幅 / Toast
     └─ 暂停遮罩
[顶] SDL_RenderPresent
```

世界层会整体加上震屏偏移（`sx/sy`），UI 层不抖——这样镜头晃但按钮不会跟着飞。

---

## 7. 文字缓存

旧版 `drawTextAt` 每次调用都：

```text
MultiByteToWideChar → CreateFontW → CreateCompatibleDC → CreateDIBSection
→ DrawTextW → 逐像素抠 alpha → CreateTextureFromSurface → DestroyTexture
```

一屏十几个按钮、每个按钮每帧一次，就是每秒上千次 GDI 调用。v2 改成：

1. 按 `(text, fontSize, maxWidth)` 查缓存；
2. 缓存里存的是**白色文字 + 覆盖率 alpha** 的纹理；
3. 绘制时用 `SDL_SetTextureColorMod` 染色、`SDL_SetTextureAlphaMod` 控制透明度；
4. 缓存超过 512 条整体清空，避免飘字种类太多把显存吃满。

`Button::SetLabel` 时会顺便量一次文字宽高并缓存，`Render` 里不再数字节（旧版用 `label.size()/3` 估中文宽度，中英混排会歪）。

---

## 8. 程序化音效

没有音频素材，所以 `Audio` 直接开一个 48kHz / 单声道 / float32 的 SDL 音频流，在回调里实时合成：

- 波形：正弦 / 方波 / 三角 / 白噪声；
- 每个音有起止频率、时长、音量、延迟；
- 包络：5ms 起音 + 尾部 30% 渐弱；
- 多个音叠加后 `tanh` 软限幅；
- 没有声卡时 `SDL_OpenAudioDeviceStream` 失败，整个模块自动静音，游戏照常跑。

音效限流：开火音最多每 65ms 一个，避免十几座塔同时开火糊成一锅粥。

---

## 9. 测试策略

`test/gameplay_tests.cpp` 不创建窗口，直接构造 `World` / `Player` / `WaveManager`，用固定 1/60 步推进，断言状态。

这样测试的是**真正的玩法代码**（不是 mock），但不需要 SDL 视频、不需要人工点按钮。整局测试还会模拟"有钱就补塔"的玩家，一路打到第 12 波，确保关卡是可通关的。

UI / 渲染 / 音效目前靠人工截图验证（README 里的图就是这么来的），后续如果要做视觉回归，可以把 `GameScene` 的渲染跑在离屏 renderer 上存 PNG 对比。
