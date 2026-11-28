# 从"看懂"到"能改" —— 这份代码怎么学

> 写给你的一篇学习笔记，不是"标准答案"。
> 目标：下一次你不需要别人帮你补完整个项目，自己就能拆出下一步。

---

## 0. 先破除一个幻觉：不是"写得多"

这次改动大概 2800 行新增/修改，散在 60 多个文件里。听起来很多，但它不是一口气写出来的，而是**几十个小步**：

```text
能编译 → 能跑 → 截图 → 找到一个 bug → 修 → 再编译
→ 加一个小系统 → 写一个测试 → 再跑 → 调数值 → 再截图
```

每一步都很小，小到"这一步只做一件事、只验证一件事"。
真正难的不是敲代码，是下面三件事：

1. **决定边界**：什么该放 `engine/`，什么该放 `game/`？
2. **决定顺序**：先修哪个 bug，后加哪个功能？
3. **决定"怎么算完成"**：编译过不算，能复现、能测试、能截图才算。

这三个能力，比"一天写一千行"值钱得多。

---

## 1. 我这次实际的工作流（可以直接抄）

```text
① 跑基线
   先编译原项目、运行、截图。知道"现在是什么样"，后面才知道"改了有没有用"。

② 读依赖
   从 main.cpp 往下读，画一张"谁 include 谁"的图。
   先看调用链，不要一头扎进 800 行的渲染文件。

③ 找"会毁掉整局"的 bug
   比如漏怪每帧扣血、怪物永远不消失——这种 bug 不修，加再多内容也没意义。

④ 先修核心循环，再加内容
   主循环时间步 → 漏怪 → 怪物所有权 → 波次 → 塔/怪机制 → UI → 表现。

⑤ 用最小复现隔离问题
   怀疑"塔打不死怪"时，不要开着游戏猜。
   写一个 20 行的 main：一张图、一座塔、一只怪，打印 hp/冷却/波次。
   跑 10 秒，问题立刻现形。

⑥ 写测试，把"这次修好了"变成"以后不会坏"
   先写单点测试，再写整局测试（模拟一个会补塔的玩家打通 12 波）。

⑦ 最后做表现和打包
   粒子、音效、震屏、README、build.bat、CMake。
   这些很重要，但它们是"锦上添花"，不是第一步。
```

你以后做任何功能，都可以套这个顺序：**基线 → 最小改动 → 验证 → 再扩展**。

---

## 2. 读代码的顺序（别从渲染开始）

按这个顺序读，每一层都只依赖下一层：

```text
main.cpp                          (9 行，装配车间)
  └─ game/TowerDefenseApp.*        (回答：第一个场景是谁)
       └─ engine/GameApp.*         (窗口、渲染器、主循环、固定步长)
            └─ engine/Scene.h      (场景契约：enter/exit/update/render)
                 ├─ game/UI/MainMenuScene.*     (最简单的场景，先读它)
                 ├─ game/UI/GameScene.*         (输入 + 界面 + 事件翻译)
                 │    └─ game/gameplay/World.*  (玩法调度，核心中的核心)
                 │         ├─ Player.*          (金币/基地/容器/战绩)
                 │         ├─ WaveManager.*     (12 波状态机)
                 │         ├─ Tower.*           (索敌/开火/升级)
                 │         ├─ Monster.*         (移动/状态/死亡)
                 │         └─ Bullet.*          (飞行/命中/穿透)
                 └─ game/UI/ResultScene.*       (结算)
```

读 `World::update()` 时，拿张纸写下它每一段的顺序：

```text
出怪 → 基地中毒 → 怪走 → 塔打 → 子弹飞 → 清理死亡/漏怪 → 分裂小怪入场 → 判胜负
```

**顺序本身就是设计**。比如"先判死亡、再判漏怪"，意味着同一帧里一只怪既被打死又走到终点，会算击杀而不是漏怪。
再比如"分裂小怪先放进临时 vector、循环结束后再入场"，是因为不能在倒序 erase 的循环里往同一个 vector push。

这些不是语法，是**状态机的时序思维**。看懂这个，比看懂任何一行渲染代码都重要。

---

## 3. 六个关键概念（都在这份代码里）

### 3.1 固定步长 vs 可变 dt

`engine/GameApp.cpp`：

```cpp
constexpr double kFixedStep = 1.0 / 60.0;
accumulator += frameTime;
while (accumulator >= kFixedStep && steps < 5) {
    scene->update(kFixedStep);
    accumulator -= kFixedStep;
}
```

为什么不用 `update(deltaTime)` 一把梭？

- 帧率 30 和 144 时，`dt` 差 4 倍；子弹一帧走 6 像素还是 30 像素，碰撞结果不一样。
- 固定步长让"1 秒 = 60 次逻辑"永远成立，减速/灼烧/冷却都可复现。
- 卡顿时最多补 5 步，防止"越卡越要补、越补越卡"的死亡螺旋。

**练习**：把 `kMaxStepsPerFrame` 改成 1，运行游戏，观察卡顿/加速时的表现，再改回来。理解"为什么需要累加器"。

### 3.2 分层与依赖方向

```text
game  →  engine      ✅ 允许
engine →  game       ❌ 禁止
```

`engine/` 不认识"塔""怪""波次"；`game/` 才认识。
`World` 不认识 `SDL_Renderer`，只产出事件；`GameScene` 才把事件翻译成粒子/音效。

**检验方法**：在 `engine/` 里搜 `Tower`、`Monster`，应该搜不到。
如果哪天你想在 `Button` 里写 `if (gameState == ...)`，就说明分层破了。

### 3.3 事件队列：玩法不碰表现

`game/gameplay/World/World.h`：

```cpp
enum class WorldEventType { BulletHit, MonsterKilled, MonsterLeaked,
                            WaveStarted, TowerFired, Victory, Defeat };
```

`World::update()` 只 push 事件；`GameScene` 每帧 `consumeEvents()`，决定放什么特效。
好处：

- 以后加联机/回放，事件流可以直接复用。
- 单元测试里不需要窗口，也能检查"漏怪有没有产生事件"。

**练习**：给 `WorldEventType` 加一个 `TowerSold`，在出售时 emit，在 `GameScene` 里播一个音效。只改三个地方，体会"解耦"的收益。

### 3.4 所有权：谁 new，谁 delete

| 对象 | 所有者 | 关键点 |
|---|---|---|
| `Tower` | `Player::towers` (`unique_ptr`) | 出售/撤销时移出销毁 |
| `Monster` | `Player::monsters` (`unique_ptr`) | 分裂小怪延迟入场 |
| `Bullet` | `Player::bullets` (`unique_ptr`) | 命中/寿命尽标记 dead |
| `Command` | `GameScene::history` | 撤销栈；出售会清空 |
| `Scene` | `GameApp::currentScene` | 换场时旧场景自然析构 |

`Bullet` 的"已命中目标"存的是 `Monster::id` 而不是指针——因为怪可能在子弹存活期间被删掉，裸指针会悬空。

**练习**：找到 `PlaceTowerCommand::undo()`，解释"为什么退款用 `addGoldRaw` 而不是 `addGold`"。
（提示：战绩里的"赚取金币"不应该把退款算成收入。）

### 3.5 自注册工厂 + 链接器的坑

每座塔/每种怪在自己 `.cpp` 末尾报名：

```cpp
static bool arrowRegistered = [] {
    TowerFactory::registerTower(TowerType::Arrow, [](float x, float y) {
        return std::make_unique<ArrowTower>(x, y);
    });
    return true;
}();
```

这段代码只有在**目标文件被链接进 exe** 时才执行。
如果打成静态库，`ArrowTower.o` 没有任何外部符号被引用，链接器会整个丢掉——运行时工厂表是空的，而且**不报错**。

这就是 `CMakeLists.txt` 里用 `OBJECT` 库而不是 `STATIC` 库的原因。
`build.bat` 则是显式把全部 `.cpp` 喂给 g++。

**这是这次最值得记住的工程坑之一**：不是所有 bug 都会报错，有些 bug 只是"东西不见了"。

### 3.6 先测量，再优化

旧版 `drawTextAt` 每次调用都 `CreateFont` + `CreateDIBSection` + `CreateTexture`。
一屏 15 个按钮、每帧一次，就是每秒上千次 GDI 调用。

新版按 `(文本, 字号, 折行宽度)` 缓存白色纹理，绘制时 `SDL_SetTextureColorMod` 染色。
这不是"我觉得它慢"，是"它每帧做了 15 次完全相同的昂贵操作"。

**练习**：在 `GameSceneRender.cpp` 里把 `drawTextAt` 换成每帧新建纹理的写法（或加日志计数），观察 FPS 变化，再改回来。
亲手感受一次"缓存"的收益，比背十遍"缓存很重要"有用。

---

## 4. 两个真实调试案例（方法比结论重要）

### 案例 A：怪到终点后基地每帧掉血

现象：怪走到基地后不消失，基地血瞬间归零。

怎么定位：

1. 读 `World::update()`，发现漏怪检测在最后，而且**只扣血、不删除**。
2. 写最小复现：生成一只怪 → `setWaypoint(path.size())` → 调用一次 `update` → 打印基地血。
3. 断言"第一次扣 3，第二次还是 3"。
4. 修：漏怪时扣血 + `erase`；测试锁死行为。

教训：**先让 bug 在 20 行代码里复现**，不要开着游戏靠猜。

### 案例 B：一座塔打不死一只普通怪

现象：塔在开火、子弹在飞、怪的血也在掉，但就是打不死，最后漏过去。

怎么定位：

1. 写 headless 诊断：一座箭塔 + 一只普通怪，每 2 秒打印 `hp`、`cooldown`、`bullets`、`alive`。
2. 发现怪在射程内只待约 4.7 秒，塔 DPS 约 22，总伤害约 103，而怪有 100 血——**差一点点**。
3. 这不是代码 bug，是**数值/时间窗口**问题。
4. 调箭塔伤害/攻速，并加"整局模拟"测试，确认 12 波可通关。

教训：**"能造成伤害"和"能击杀"是两件事**。用数据算"停留时间 × DPS vs 血量"，比感觉靠谱。

---

## 5. 给你的练习（从易到难，带验收标准）

> 不要一次做五个。一次只做一个，做完编译、截图、写测试，再做下一个。

### 练习 1：加一座"狙击塔"（入门，1~2 小时）

目标：超远射程、低攻速、高单发伤害，专门点杀坦克/BOSS。

涉及：

- `game/gameplay/Tower/Tower.h` 的 `TowerType` 加 `Sniper`
- 新建 `SniperTower.h/.cpp`，末尾报名
- `game/UI/GameScene.cpp` 的商店卡片数组从 6 改成 7（注意布局）
- `build.bat`、`CMakeLists.txt` 加新 `.cpp`
- `test/gameplay_tests.cpp` 加价格/射程断言

验收：

- 游戏里能买、能放、能开火；
- 价格和伤害符合你的设计；
- `test.bat` 全绿；
- 你能解释"为什么只加文件、不改 `TowerFactory`"。

### 练习 2：给塔画"装填冷却环"（渲染 + 读状态，2 小时）

目标：塔底座外圈画一段圆弧，表示距离下次开火还有多久。

涉及：

- `Tower::getCooldown()` / `getFireRate()`
- `game/UI/GameSceneRender.cpp` 的 `drawTower()`
- `engine/render/Shape.h` 自己加一个 `arc()`（提示：用线段逼近，别上贝塞尔）

验收：

- 刚开火时环是满的，冷却结束环消失/变亮；
- 不改变任何玩法数值；
- 截图对比。

### 练习 3：第二张地图 + 选图（数据 + 场景，半天）

目标：主菜单开始游戏时能选"蜿蜒小径 / 双折线"，两张 JSON 地图。

涉及：

- 复制 `game/data/filepath.json` 改成第二张，改路径和格子；
- `Map::loadFromJson` 已经支持任意图；
- 场景之间怎么传"选哪张图"？提示：`GameSession` 那种一次性中转，或者给 `GameScene` 构造函数加参数 + 注册时用不同 `SceneType`；
- 注意 `build.bat` 的 `xcopy` 会拷整个 `data/`。

验收：

- 两张图都能加载、路径不同、都能打完；
- 坏图（路径越界）仍然被拒绝；
- 你能说清"为什么场景切换只传 `SceneType` 会不够用"。

### 练习 4：怪会拆塔（设计 + 状态，1~2 天）

目标：给 `Tower` 加 HP；怪走到塔旁边会停下来攻击塔；塔被拆掉后格子释放。

涉及：

- `Tower` 加 `hp/maxHp/takeDamage`，死亡事件；
- `Monster` 加"攻击目标/攻击间隔"；
- `World` 的更新顺序要改：怪攻击塔 → 塔死亡清理 → 格子释放；
- UI 加塔血条；
- 新增失败条件？塔全没了但基地还在，算不算输？

验收：

- 塔会被拆，拆完格子能重新建；
- 不出现悬空指针（塔死了，怪的目标要清）；
- 有测试覆盖"塔死亡后怪物继续走"。

这题没有标准答案，重点是把"状态机 + 所有权 + 事件"串起来。

### 练习 5：波次写进 JSON（数据驱动，1 天）

目标：`WaveManager::buildWaves()` 里硬编码的 12 波，改成 `data/waves.json`。

涉及：

- JSON 结构设计（wave / groups / hpMul / gap）；
- 解析 + 校验（未知怪物类型要报错，不能静默）；
- 默认值/缺字段处理；
- 测试：坏 JSON 被拒绝，好 JSON 能生成同样数量的怪。

验收：

- 改 JSON 就能调难度，不用重编译；
- 解析失败有明确日志/弹窗；
- 你能解释"为什么数据驱动不是把什么东西都塞进 JSON"（行为/逻辑仍应留在代码里）。

---

## 6. 怎么用 AI 学习，而不是被 AI 替代

这次你看到的是"AI 把活干完"。但更有价值的用法是：

1. **让它先给计划**：  
   "我想给怪加拆塔，先别写代码，列出需要改的文件、顺序、风险和验收标准。"
2. **一次只要一个小 diff**：  
   "只改 Tower 加 HP，不要动 UI，给我 diff 和为什么。"
3. **让它当审查员**：  
   "这是我写的 `World::update`，找状态顺序/所有权/边界条件的 bug。"
4. **让它出题**：  
   "根据我的代码，出 5 个由易到难的修改题，不要答案。"
5. **每个改动都自己编译、自己跑、自己写一句"我验证了什么"**。  
   不编译的代码，等于没写。

最危险的不是"AI 写得比你快"，是"你看完觉得懂了，但自己从零写不出来"。
破解方法只有一个：**关掉对话，自己写一遍最小的版本**。

---

## 7. 推荐资源

- **SDL3 Wiki**：`https://wiki.libsdl.org/SDL3/` —— 查 API 的第一站，比搜博客准。
- **cppreference**：`https://en.cppreference.com/` —— `unique_ptr`、`std::function`、`vector` 的权威解释。
- **Game Programming Patterns**（免费在线）：`https://gameprogrammingpatterns.com/` —— 游戏循环、组件、事件队列、对象池，正好对应你项目里的东西。
- **Handmade Hero**（Casey Muratori）：看一个人从零写游戏，重点看"他怎么调试"，不是抄代码。
- **Game Engine Architecture**（Jason Gregory）：以后想系统学引擎时再读，现在读会有点重。

---

## 8. 最后

你不是"太菜"。你只是**一个人同时扛了引擎、玩法、UI、构建、数值、文档**，而且没有测试和截图反馈，所以每一步都像在黑箱里摸。

把项目拆成"一次只改一个东西、一次只验证一个东西"，你会发现进度快得吓人。
这份代码里的每个系统，拆开看都不难；难的是它们怎么拼在一起——而拼装图，就是 `World::update()` 的那几行顺序。

下次想练手，直接挑练习 1。卡住了就带着"你改到哪、报什么错、你期望什么"来问，我陪你把这一座塔从头到尾做出来。
