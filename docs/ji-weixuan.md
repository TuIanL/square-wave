# 冀未宣的项目分工

你负责《方波》的**实体、怪物 AI、回合计数、关卡设计和 Windows 验收**。第一项任务是 [#4 Player 移动雏形](https://github.com/TuIanL/square-wave/issues/4)。首个 PR 交付能独立测试的玩家位置和移动逻辑。到 M2 再接入猎手与完整回合。

## 第一天怎么开始

1. 在 Windows 克隆 [项目仓库](https://github.com/TuIanL/square-wave)，按照 [README](../README.md) 完整构建一次，确认能打开黑色窗口。首次配置会下载 raylib 5.5。
2. 读 [公共接口 PR #17](https://github.com/TuIanL/square-wave/pull/17/files) 里的 `Types.h`、`Config.h` 和 `EntityInterfaces.h`。草案仍在评审。先确认玩家初始位置和 HP 如何传入、谁校验移动目标，以及 `WorldView` 提供哪些查询。接口合入后，从最新 `main` 开 `ji/player-movement`。
3. 在 `src/entity/` 写可实例化的玩家实现，先保存出生位置和初始 HP，提供位置查询及 `moveTo()`。用固定起点测试移动后坐标，测试放在 `tests/`。把目标格合法性和回合结算交给 `World`。
4. 在 PR 描述里写 `Closes #4`，附上 Windows 构建与测试结果。

## 里程碑与验收

| 阶段 | 交付 | 验收 |
| --- | --- | --- |
| M1 [#4](https://github.com/TuIanL/square-wave/issues/4) | `Player` 移动雏形，验证 Windows 工具链 | 从固定出生点创建玩家，执行一次移动并读到预期坐标，逻辑测试可独立运行。 |
| M2 [#7](https://github.com/TuIanL/square-wave/issues/7) | `TurnManager`、`Hunter`，与刘腾罡联调拾取、胜负和回合 | 猎手收到噪声后能绕墙追向最后已知位置。简化关卡可收齐碎片、走到出口并进入结算。 |
| M3 [#10](https://github.com/TuIanL/square-wave/issues/10) | `Warden` 巡逻与警报、眩晕和回合规则测试 | 测试墙遮挡视野、警报触发猎手追踪、眩晕跳过两次行动，以及一次有效动作只推进一回合。 |
| M4 [#11](https://github.com/TuIanL/square-wave/issues/11) | 第 2、3 关与 Windows 压缩包 | 第 2 关配置 1 猎手和 1 守卫，第 3 关配置 2 猎手和 2 守卫。交付可执行文件和 `assets/`，在一台未装开发环境的 Windows 电脑解压实测，记录启动、通关和所需运行库。 |
| M5 [#15](https://github.com/TuIanL/square-wave/issues/15) | 交付实体模块报告素材与 AI 辅助记录 | 附 `Entity` 继承类图、虚析构与 `unique_ptr` 的代码位置及代表性测试。将真实的 AI 对话、报错与修复截图整理到 `docs/llm/`。 |

## 和其他模块怎么接

- **实体与回合**。`Entity` 提供行动、噪声和眩晕接口，`TurnManager` 提供计数、移墙时点和预警判断。刘腾罡的 `World` 统一调度玩家、拾取、怪物和胜负。联调时确认撞墙消耗一回合、越界输入不消耗回合、多个怪物同时碰撞最多扣 1 HP，以及踏上已打开的出口立即判胜。
- **猎手与守卫**。猎手通过 `NoiseEvent` 获得最后已知位置，每回合最多走一格，BFS 只查询可走地图。守卫每两回合走一格，沿编号巡逻点行动。它通过 `WorldView::canSeePlayer()` 查询前方 3 格，墙体遮挡视线。发现玩家后由 `World` 把警报广播给猎手，提前和刘腾罡确认告警结果如何交回 `World`。
- **地图与插件**。周睿言负责加载测试关卡和解释地图标记。设计正式关卡时沿用这一格式，保持唯一出生点、3 块碎片和至少 1 个出口。与周睿言对齐 `PulseMod` 的装备和使用次数约定，玩家持有插件时使用 `unique_ptr`。
- **提交与测试**。实体和回合逻辑在纯 C++ 环境下测试。需要改 `src/common/` 时单独开 PR，请另外两人评审。功能 PR 由周睿言评审，涉及 `World` 联调时请刘腾罡评审。

在仓库根目录执行以下命令可单独运行已注册的逻辑测试。

```powershell
cmake -S . -B build-logic -DSQUARE_WAVE_BUILD_GAME=OFF
cmake --build build-logic --config Release
ctest --test-dir build-logic -C Release --output-on-failure
```
