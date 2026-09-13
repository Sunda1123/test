#include "GameScene.h"
#include "HUD.h"
#include "../../engine/SceneRegistry.h"   // 报名用
#include "../../engine/UI/HealthBar.h"   // 血条是通用控件，住 engine 层
#include "../../engine/UI/TextRenderer.h"  // drawTextAt（显示等级/价格）
#include "../gameplay/Command/PlaceTowerCommand.h"   // 放塔命令（回撤要用，用别人先打招呼）
#include <cstdlib>   // exit()
#include <string>    // std::to_string（显示等级/价格用）




//⚡构造函数（开机）
// 构造：窗口/渲染器归引擎 GameApp 管，场景只管"我这一屏要准备什么"：载地图+摆按钮
GameScene::GameScene() : Scene(SceneType::SinglePlayer) {
    //  加载地图（地图归 World 管）
    //  ⚠️ 路径以【exe 所在目录】为基准，不是"运行目录" —— 这样 exe 拷到哪都能跑
    //     SDL_GetBasePath() 返回 exe 所在文件夹（带结尾分隔符）
    //     返回类型是 const char* → 内存归 SDL 自己管，【不要】free（SDL2 是 char* 要 SDL_free，3 改了）
    std::string mapPath = "data/filepath.json";        // 兜底：万一拿不到 base path
    if (const char* base = SDL_GetBasePath()) {
        mapPath = std::string(base) + "data/filepath.json";
    }

    if (!world.loadMap(mapPath)) {
        SDL_Log("地图加载失败！找不到：%s", mapPath.c_str());
        // ⚠️ 必须写 std::exit：因为本类继承了 Scene::exit()，那个名字把全局的 ::exit(int) 遮住了
        std::exit(1);
    }
    surchPlaceTowerBtn.setRect({760, 20, 120, 40});    // 选择放塔按钮
    placeArrowTowerBtn.setRect({650, 70, 120, 40});    // 放箭塔按钮
    placeCannonTowerBtn.setRect({650, 120, 120, 40});    // 放炮塔按钮
    placeMagicTowerBtn.setRect({650, 170, 120, 40});    // 放法塔按钮
    placeIceTowerBtn.setRect({650, 220, 120, 40});    // 放冰塔按钮
    placeTarTowerBtn.setRect({650, 270, 120, 40});    // 放焦油塔按钮
    placeGoldTowerBtn.setRect({650, 320, 120, 40});    // 放金币塔按钮
    spawnMonsterBtn.setRect({760, 70, 120, 40});  // 放怪按钮 TODO: 以后也要做成多怪选择（现在是等多怪出生点，再写选中怪出生点之后弹出选哪个怪）
    upgradeBtn.setRect({760, 170, 120, 40});  //升级按钮TODO：等后边开分支升级，可以用轮盘，来个超多升级方向，给engine的math加点料
    upgradeBtn.SetLabel("升级", 18);
    undoBtn.setRect({760, 120, 120, 40});    // 撤销按钮（撤回上一步放塔）

    //绑定文字：rect 就是框，字按 rect 居中贴上去（常驻按钮也要字，不然没字怪怪的）
    placeArrowTowerBtn.SetLabel("箭塔",   18);
    placeCannonTowerBtn.SetLabel("加农炮", 18);
    placeMagicTowerBtn.SetLabel("魔法",   18);
    placeIceTowerBtn.SetLabel("冰",      18);
    placeTarTowerBtn.SetLabel("焦油",    18);
    placeGoldTowerBtn.SetLabel("金币",   18);

    surchPlaceTowerBtn.SetLabel("选择放塔", 18);
    spawnMonsterBtn.SetLabel("放怪", 18);
    undoBtn.SetLabel("撤销", 18);
}

// （析构不用写：SDL 清理归引擎基类 GameApp 析构管；塔/怪归 World/Player 析构管）


// （occupy 是 Map 的活，已放回 Map.cpp——GameScene 只负责调用 map.occupy，不碰格子细节）


//处理事件：引擎 poll 好【一个】事件喂进来，我只管"这一个事件我怎么办"
void GameScene::processEvents(const SDL_Event& event) {
    // 记录：这次事件是不是点到了 UI 按钮（点了就不当"点地图放塔"，防误触重置 placingTower）
    bool clickedUI = false;

    // "选择放塔"按钮：点一下展开/收起塔菜单
    if (surchPlaceTowerBtn.HandleEvent(event)) {
        showTowerMenu = !showTowerMenu;
        clickedUI = true;
    }

    // 放怪按钮：常驻，点就出怪
    if (spawnMonsterBtn.HandleEvent(event)) {
        world.player.spawnMonster(world.map.getPath()[0].x, world.map.getPath()[0].y);
        clickedUI = true;
    }

    // 撤销按钮：撤回上一步放塔（退钱+删塔+清格）
    if (undoBtn.HandleEvent(event)) {
        undo();
        clickedUI = true;
    }

    // 升级按钮：给当前选中的塔升一级
    // 两道门：① 得选中了一座塔  ② 钱得够
    if (upgradeBtn.HandleEvent(event)) {
        clickedUI = true;
        if (selectedTower && world.player.getGold() >= selectedTower->getUpgradeCost()) {
            world.player.addGold(-selectedTower->getUpgradeCost());   // 扣钱（addGold 收负数就是花）
            selectedTower->upgrade();                                 // ★ 多态：各塔跑自己那份 upgrade
        }
    }

    // 键盘 U 也能撤销（点按钮之外给个快捷键）
    if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_U) {
        undo();
    }

    // 临时回主菜单：ESC（以后会改成"暂停"，暂停菜单里再选回主菜单）
    if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_ESCAPE) {
        requestSceneChange(SceneType::MainMenu);
    }

    // 调试键 K：直接把基地血打空（不然要等 100 次才能看到结算界面）
    if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_K) {
        world.player.takeBaseDamage(world.player.getMaxBaseHealth());
    }

    // 塔菜单展开时才接收 6 个塔按钮（点哪个→选它+进放置+收起菜单）
    if (showTowerMenu) {
        bool onArrow  = placeArrowTowerBtn.HandleEvent(event);
        bool onCannon = placeCannonTowerBtn.HandleEvent(event);
        bool onMagic  = placeMagicTowerBtn.HandleEvent(event);
        bool onIce    = placeIceTowerBtn.HandleEvent(event);
        bool onTar    = placeTarTowerBtn.HandleEvent(event);
        bool onGold   = placeGoldTowerBtn.HandleEvent(event);
        if (onArrow || onCannon || onMagic || onIce || onTar || onGold) clickedUI = true;

        if (onArrow)  { world.player.setTowerType(TowerType::Arrow);  placingTower = true; showTowerMenu = false; }
        if (onCannon) { world.player.setTowerType(TowerType::Cannon); placingTower = true; showTowerMenu = false; }
        if (onMagic)  { world.player.setTowerType(TowerType::Magic);  placingTower = true; showTowerMenu = false; }
        if (onIce)    { world.player.setTowerType(TowerType::Ice);    placingTower = true; showTowerMenu = false; }
        if (onTar)    { world.player.setTowerType(TowerType::Tar);    placingTower = true; showTowerMenu = false; }
        if (onGold)   { world.player.setTowerType(TowerType::Gold);   placingTower = true; showTowerMenu = false; }
    }

    // 放置模式：点地图 → 放当前选中的塔（这次点了 UI 按钮就不算点地图）
    if (placingTower && !clickedUI && event.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
        int col = event.button.x / world.map.getTileSize();   // 像素 → 格子
        int row = event.button.y / world.map.getTileSize();
        // 能建 + 钱够才放（execute 一定成功，history 里的命令都"做过"，撤销才安全）
        if (world.map.isBuildable(col, row) &&
            world.player.getGold() >= world.player.getTowerCost()) {
            float cx = col * world.map.getTileSize() + world.map.getTileSize()/2.0f;  // 格子中心
            float cy = row * world.map.getTileSize() + world.map.getTileSize()/2.0f;
            // 走"命令模式"：放塔打包成一条命令压进历史，以后能撤销（退钱+删塔+清格）
            history.push_back(std::make_unique<PlaceTowerCommand>(&world.player, &world.map, cx, cy));
            history.back()->execute();   // execute 自己干：放塔+扣钱+占格
        }
        placingTower = false;
    }

    // 非放置模式：点地图 = 选中那座塔（点空处 = 取消选中）
    if (!placingTower && !clickedUI && event.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
        float mx = event.button.x, my = event.button.y;
        float bestSq = 20.f * 20.f;   // 距离【平方】阈值：20 像素内才算点中（免开方）
        Tower* best = nullptr;        // 借用指针：只记地址，不抢所有权

        for (auto& t : world.player.towers) {   // ⚠️ auto& 必须带 &（unique_ptr 不能拷贝）
            SDL_FPoint p = t->getPos();
            float dx = mx - p.x;
            float dy = my - p.y;
            float sq = dx * dx + dy * dy;
            if (sq < bestSq) { bestSq = sq; best = t.get(); }   // t.get() = 借地址
        }
        selectedTower = best;   // 一个都没点中 → best 还是 nullptr → 顺便就是"取消选中"
    }
}


//逻辑更新：玩法全在 World 里，界面只负责喊它
void GameScene::update(float dt){
    world.update(dt);

    // 胜负判定：基地血空了 → 申请切到结算界面
    // （玩法层只报告事实，跳不跳由界面层决定 —— GameScene 就是那个"界面层"）
    if (world.player.getBaseHealth() <= 0) {
        requestSceneChange(SceneType::GameOver1);   // 单机局的失败
    }
}


//绘制：renderer 由引擎（run）传进来——场景不自己开窗口，只管往纸上画
void GameScene::render(SDL_Renderer* renderer) {
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);

        world.map.render(renderer);

        // 画塔（蓝色方块）
        for (auto& t : world.player.towers) {
            SDL_FPoint p = t->getPos();
            SDL_SetRenderDrawColor(renderer, 50, 100, 255, 255);
            SDL_FRect rect = { p.x - 10, p.y - 10, 20, 20 };
            SDL_RenderFillRect(renderer, &rect);

            // 选中的那座：外面再套一个黄框（不然玩家不知道选中的是谁）
            if (t.get() == selectedTower) {
                SDL_SetRenderDrawColor(renderer, 255, 220, 60, 255);
                SDL_FRect hl = { p.x - 14, p.y - 14, 28, 28 };
                SDL_RenderRect(renderer, &hl);   // 描边（SDL3 里叫 RenderRect）
            }
        }

        // 画怪（红色方块）
        for (auto m : world.player.monsters) {
            SDL_FPoint p = m->getPos();
            SDL_SetRenderDrawColor(renderer, 220, 50, 50, 255);
            SDL_FRect rect = { p.x - 8, p.y - 8, 16, 16 };
            SDL_RenderFillRect(renderer, &rect);
        }

        // 画子弹（默认黄色小点；焦油弹会 override 成焦绿色）
        for (auto& b : world.player.bullets) {
            SDL_FPoint p = b->getPos();
            SDL_Color c = b->getColor();
            SDL_SetRenderDrawColor(renderer, c.r, c.g, c.b, c.a);
            SDL_FRect rect = { p.x - 3, p.y - 3, 6, 6 };
            SDL_RenderFillRect(renderer, &rect);
        }
        // 金币框 + 金币数字（左上角）
        drawGoldBox(renderer, 20, 20, 150, 30, world.player.getGold());

        // 基地血条（金币框下方 y=60，留 10 像素间距）
        // 血条数据统一从 Player 拿（getBaseHealth / getMaxBaseHealth）
        drawHealthBar(renderer, 20, 60, 150, 20,
                      (float)world.player.getBaseHealth() / (float)world.player.getMaxBaseHealth());

        // 右侧栏：常驻 = 选择放塔 + 放怪；点"选择放塔"才展开 6 塔菜单
        surchPlaceTowerBtn.Render(renderer);
        if (showTowerMenu) {
            placeArrowTowerBtn.Render(renderer);
            placeCannonTowerBtn.Render(renderer);
            placeMagicTowerBtn.Render(renderer);
            placeIceTowerBtn.Render(renderer);
            placeTarTowerBtn.Render(renderer);
            placeGoldTowerBtn.Render(renderer);
        }
        spawnMonsterBtn.Render(renderer);
        undoBtn.Render(renderer);

        // 升级按钮：只在选中塔时出现，而且【跟着塔走】
        if (selectedTower) {
            SDL_FPoint tp = selectedTower->getPos();
            const float bw = 120.f, bh = 40.f, gap = 25.f;   // 按钮尺寸 + 离塔的间距

            // 窗口宽度：renderer → window（不用麻烦引擎给场景开口子）
            int winW = 800;
            if (SDL_Window* win = SDL_GetRenderWindow(renderer)) {
                SDL_GetWindowSize(win, &winW, nullptr);
            }

            // 默认贴塔正下方；顶到左边界就挪到塔右边，顶到右边界就挪到塔左边
            float bx = tp.x - bw / 2.f;
            if (bx < 0.f)             bx = tp.x + gap;         // 超左 → 放塔右侧
            else if (bx + bw > winW)  bx = tp.x - gap - bw;    // 超右 → 放塔左侧

            upgradeBtn.setRect({bx, tp.y + gap, bw, bh});   // rect 一变，HandleEvent 的命中区自动跟着变
            upgradeBtn.Render(renderer);
            // 顺便显示等级和升级价格（不然玩家不知道点了到底有没有变化）
            std::string info = "Lv." + std::to_string(selectedTower->getLevel()) + " 升级需 " + std::to_string(selectedTower->getUpgradeCost());
            drawTextAt(renderer, info, 20, 100, 20, 255, 220, 60);
            SDL_FPoint p = selectedTower->getPos();
            upgradeBtn.setRect({p.x - 60, p.y + 25, 120, 40});   // 塔正下方
            upgradeBtn.Render(renderer);
        }
        SDL_RenderPresent(renderer);

}

// 主循环不用写：run() 继承自引擎 GameApp（发令枪），自动调上面三个钩子

// 撤销上一步：让栈顶命令"还账"（退钱+删塔+清格），然后弹掉它
void GameScene::undo() {
    // ⚠️ 被撤销的塔会被销毁 → selectedTower 就悬空了，先清掉（借用指针的寿命管理）
    selectedTower = nullptr;

    if (history.empty()) return;   // 没操作可撤（空栈不慌）
    history.back()->undo();        // 命令自己知道怎么还账
    history.pop_back();            // 撤完这条就扔
}

// ===== 报名（自注册）=====
// 这一行就是"加新场景"的全部成本：场景自己报名，别人一个字都不用改
static bool regGameScene = [] {
    SceneRegistry::reg(SceneType::SinglePlayer, [](SceneType) {
        return std::make_unique<GameScene>();
    });
    return true;
}();
