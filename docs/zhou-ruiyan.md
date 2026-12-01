# 周睿言的项目分工

你负责《方波》的**地图与方形脉冲**。你的代码给刘腾罡的 `World` 提供地图查询、扫描结果和移墙操作。第一项任务是 [#3 测试关卡与地图加载](https://github.com/TuIanL/square-wave/issues/3)。首个 PR 交付一个能被加载的测试关卡、基本地图查询和加载校验。

## 第一天怎么开始

1. 在 Windows 克隆 [项目仓库](https://github.com/TuIanL/square-wave)，按照 [README](../README.md) 完整构建一次，确认能打开黑色窗口。首次配置会下载 raylib 5.5。
2. 读 [公共接口 PR #17](https://github.com/TuIanL/square-wave/pull/17/files) 里的 `Types.h`、`Config.h` 和 `WorldInterfaces.h`。草案仍在评审。先核对 `LevelLoader` 如何提供玩家出生点、碎片、出口等标记，以及地图查询的越界行为。在 PR 里和刘腾罡、冀未宣定下接口后，基于合入接口的 `main` 开 `zhou/level-loader`。
3. 在 `src/world/` 写 `Grid<T>`、`Level` 和 `LevelLoader` 的最小实现。提交一个纯文本测试关卡。在 `tests/` 加载它，并验证一个非法关卡会报错。
4. 在 PR 描述里写 `Closes #3`，附上 Windows 构建与测试结果，并标出测试关卡文件。

## 里程碑与验收

| 阶段 | 交付 | 验收 |
| --- | --- | --- |
| M1 [#3](https://github.com/TuIanL/square-wave/issues/3) | 测试关卡、地图加载和查询 | 支持合法地图。行宽不一致、玩家出生点数量不为 1、碎片数量不为 3 或缺少出口时，给出可定位的错误。 |
| M2 [#6](https://github.com/TuIanL/square-wave/issues/6) | `Raycaster`、`PulseMod` 及两种插件 | 先跑通基础扫描，再联调两种插件。用固定小地图验证直线穿过格子、第一面墙遮挡及发射前参数生效。 |
| M3 [#9](https://github.com/TuIanL/square-wave/issues/9) | 第三种插件、移墙、BFS 可达性检查与回滚 | 墙只能移动到允许的相邻空地。验证一次合法移墙，以及一次堵住目标后整批回滚的情况。 |
| M4 [#13](https://github.com/TuIanL/square-wave/issues/13) | 和全组试玩，调整扫描、插件、移墙数值 | 把修改理由和试玩结果记录在 Issue 中，公共参数通过 `Config.h` 及接口 PR 同步。 |
| M5 [#16](https://github.com/TuIanL/square-wave/issues/16) | 交付地图与脉冲模块的报告素材 | 提供 `PulseMod` 类图，并说明 `Grid<T>`、运算符重载、Bresenham 和 BFS 回滚各自在代码中的位置。 |

## 和其他模块怎么接

- **地图**。关卡文本使用 `#` 外墙、`=` 可移动墙、`.` 地面、`P` 玩家、`H` 猎手、`W` 守卫、`F` 碎片、`I` 道具、`D` 出口及 `1`–`9` 守卫巡逻点。和冀未宣在 #3 商定标记的坐标约定及第 2、3 关复用的文件格式。
- **扫描**。从玩家位置向半径 `R` 的正方形边框发射 Bresenham 射线。默认 `R=6`，边框有 48 个目标。基础射线到第一面墙即停止，返回被照亮的墙和经过的格子。`World` 按结果更新闪光、怪物回声、噪声和眩晕。
- **插件与移墙**。插件通过 `PulseMod::onCast()` 改写 `PulseSpec`。伤害增加眩晕回合，穿透允许射线越过首面墙，静默关闭扫描噪声。和冀未宣商定插件次数及装备状态如何接入。移墙由 `World` 调用，`WallShifter` 检查玩家到剩余碎片和出口的连通性，检查时把锁住的出口视为可通行。
- **提交与测试**。地图和扫描在纯 C++ 环境下测试，测试置于 `tests/`。需要调整 `src/common/` 时单独开 PR，请另外两人评审。功能 PR 由冀未宣评审，涉及 `World` 联调时请刘腾罡评审。

在仓库根目录执行以下命令可单独运行已注册的逻辑测试。

```powershell
cmake -S . -B build-logic -DSQUARE_WAVE_BUILD_GAME=OFF
cmake --build build-logic --config Release
ctest --test-dir build-logic -C Release --output-on-failure
```
