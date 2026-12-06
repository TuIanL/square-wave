# 方波

《方波》是《面向对象技术》课程大作业：一款黑暗迷宫中的回合制雷达潜行游戏。C++17 + raylib 编写，macOS、Windows 和浏览器都能玩。

玩家看不见地图，只能发射**方形脉冲**探路：每条射线只照亮它碰到的第一面墙，墙会亮 3 个回合。但每次扫描也会把你的位置暴露给所有猎手。收集 3 块碎片打开出口，就能逃出去。

## 玩法

| 按键 | 作用 |
| --- | --- |
| 方向键 / WASD | 移动一格（撞墙也消耗一回合，并发出小范围噪声） |
| 空格 | 发射方形脉冲（扫描） |
| Q | 原地等待一回合 |
| O | 猎魔人在当前格放置一个陷阱（消耗一回合） |
| 1 / 2 / 3 | 装备或卸下对应插件，下一次扫描时生效（不消耗回合） |
| H | 帮助 |
| R | 重开本关 |
| Esc | 返回菜单 |
| F1 | 调试：显示整张地图（演示用） |

- **墙**：青色墙固定不动；洋红色墙每 15 回合随机移动一次，移动前 2 回合有预警。移动后保证碎片和出口依然连通。
- **猎手**（红色圆形回声）：听到噪声会沿最短路追踪。平静时每回合有一半概率移动；第 30 回合起生气，每回合走一步；第 90 回合起暴怒，每回合走两步。主动撞上暴怒猎手会扣 2 点生命。
- **守卫**：沿巡逻路线移动，能看到正前方 3 格；看到你就拉响警报，所有猎手都会知道你的位置。
- **插件**：`眩晕` 让脉冲扫到的怪物停顿 2 回合；`穿透` 让射线多穿过一面墙；`静默` 让这次扫描不发出噪声。
- 生命耗尽即失败。通关后按 `回合数 + 2 × 扫描次数` 计分，评 S / A / B / C 级。

选关后用方向键或 A / B 选择角色，按回车确认。通关后进入下一关会继承角色及技能状态，重开则恢复本关开局时的技能状态。

- **A 逃生者**：每趟闯关可抵挡一次致命伤，保留 1 点生命并独行 3 次。独行期间怪物暂停，移墙倒计时冻结，守卫无法探查玩家，扫描和撞墙也不会暴露玩家位置。
- **B 猎魔人**：收集碎片时若有空栏，可获得一个陷阱。最多储存 2 个，每个占一格装备栏。猎手踩到时显形，平静、生气、暴怒对应控制 3、1、0 回合。守卫经过陷阱时不受影响。

## 编译和运行

需要 CMake 3.20 以上和 C++17 编译器（macOS 用 Xcode Command Line Tools，Windows 用 Visual Studio 2022「使用 C++ 的桌面开发」）。第一次配置会自动下载 raylib 5.5。

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

- macOS / Linux：`./build/square-wave`
- Windows（Visual Studio 生成器）：`.\build\Release\square-wave.exe`

关卡等资源会自动复制到可执行文件旁边的 `assets/` 目录。只想编译逻辑和测试、不下载 raylib 时，配置命令里加 `-DSQUARE_WAVE_BUILD_GAME=OFF`。

中文界面使用 `assets/fonts/` 中的 Noto Sans SC 精简字库。新增界面文字时，需要把新字符同步加入 `glyphs.txt` 并重新生成字体子集，避免出现缺字方框。字体内保留了 SIL 开源字体许可证 1.1 的授权信息。

### 网页版

推送到 `main` 后，`.github/workflows/web.yml` 会用 Emscripten 编译出网页版，并发布到 GitHub Pages（需要在仓库 Settings → Pages 里把 Source 设为 **GitHub Actions**）。本地编译网页版：

```sh
emcmake cmake -S . -B build-web -DCMAKE_BUILD_TYPE=Release
cmake --build build-web
python3 -m http.server -d build-web   # 浏览器打开 http://localhost:8000
```

## 项目结构

```
src/common/   公共类型：Vec2i（运算符重载）、Grid<T>（模板）、Config、Action/PulseSpec/ScanResult 等
src/world/    地图与脉冲：Level、LevelLoader、Raycaster、PulseMod 及三个插件、WallShifter
src/entity/   实体：Entity 抽象基类、Player、Hunter、Warden、Pathfinder（BFS）、TurnManager
src/game/     World：唯一的回合调度者，按固定顺序执行回合、广播噪声、判定胜负
src/core/     表现层（只有这里用 raylib）：Game、Scene 及菜单/游戏/结算场景、渲染、合成音效、存档
assets/levels 三个关卡（文本格式见 src/world/LevelLoader.h）
assets/fonts  中文界面使用的精简字体与字形清单（Noto Sans SC，SIL 开源字体许可证 1.1）
tests/        逻辑测试（CTest），包括“三个关卡都能通关”的自动跑图测试
web/          网页版外壳页面
```

## 面向对象设计要点

| 知识点 | 位置 |
| --- | --- |
| 继承与运行时多态 | `Entity` → `Player` / `Hunter` / `Warden`，`World` 每回合遍历 `vector<unique_ptr<Entity>>` 调用 `update()`；`Scene` → `MenuScene` / `GameScene` / `ResultScene` |
| 抽象类与纯虚函数 | `Entity::update()`、`PulseMod::onCast()`、`Scene::update()/render()`、`WorldView` 接口 |
| 策略模式与开闭原则 | `PulseMod` 插件：扫描时只调用 `onCast()`，新增插件不改扫描代码 |
| 虚析构函数 | 三个基类都是虚析构；测试里用 `Hunter::liveCount()` 验证经基类指针销毁时派生类析构被调用 |
| 智能指针与所有权 | `unique_ptr` 管理场景、怪物、插件；`World` 直接持有地图和玩家 |
| 封装 | `Level` 的格子私有，只能通过查询和 `moveWall()` 修改；怪物只能通过 `WorldView` 只读查询了解世界，拿不到玩家坐标 |
| 运算符重载 / 模板 | `Vec2i` 的 `+ - += == != <<`、`Direction` 取反；`Grid<T>` 同时用于地图和 BFS 距离表 |
| RAII 与异常 | `WindowContext`、`SoundBank` 构造即初始化、析构即释放；关卡格式错误抛 `std::runtime_error` |
| 其他课程知识 | BFS 寻路与连通性检查、Bresenham 直线算法 |
