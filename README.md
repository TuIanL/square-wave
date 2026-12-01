# 方波 · Square Wave

《方波》是一个面向对象课程项目。玩家在黑暗迷宫里用方形脉冲探路，在怪物追踪下收集碎片并找到出口。当前工程启动后会显示黑色窗口，按 Esc 或关闭按钮退出。

## 编译和运行

需要 CMake 3.20 或更高版本及 C++17 工具链。macOS 可使用 Xcode Command Line Tools，Windows 可使用 Visual Studio 的「使用 C++ 的桌面开发」工作负载。首次配置会下载 raylib 5.5。

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

macOS 下运行 `./build/square-wave`。Windows 使用 Visual Studio 生成器时，在 PowerShell 中运行 `.\build\Release\square-wave.exe`。使用 Ninja 等单配置生成器时，可执行文件在 `build` 根目录。

只构建逻辑测试时，可在配置命令中加入 `-DSQUARE_WAVE_BUILD_GAME=OFF`，跳过 raylib 下载和窗口程序。

## 分工与协作

| 成员 | 目录 | 分支前缀 |
| --- | --- | --- |
| 刘腾罡 | `src/core/`，协调 `src/common/` | `liu/` |
| 周睿言 | `src/world/` | `zhou/` |
| 冀未宣 | `src/entity/` | `ji/` |

公共接口放在 `src/common/`，逻辑测试放在 `tests/`，素材放在 `assets/`，项目文档放在 `docs/`。只有 `src/core/` 的表现层直接使用 raylib。

从最新的 `main` 为每个 Issue 开分支，通过 PR 合入。在 PR 描述里写 `Closes #编号`。macOS 和 Windows 的构建及测试通过并获得评审后，用 Squash and merge 合并。跨模块接口改动单独开 PR，由另外两人评审。
