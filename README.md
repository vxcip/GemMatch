# 宝石消消乐（GemMatch）

北京交通大学计算机学院《数据结构综合实训》专题 06 项目。项目以宝石消消乐为案例，完成从核心算法、独立棋盘、同盘演示到 Windows 图形界面成品的多轮迭代，并使用 GitHub 管理版本、任务和发布。

[![Core CI](https://github.com/vxcip/GemMatch/actions/workflows/core-ci.yml/badge.svg?branch=main)](https://github.com/vxcip/GemMatch/actions/workflows/core-ci.yml)

- **当前交付：第四版图形界面成品 `v4.1-ui`** — [Release](https://github.com/vxcip/GemMatch/releases/tag/v4.1-ui)
- **项目看板** — [GemMatch 迭代看板](https://github.com/users/vxcip/projects/1)
- **任务与缺陷** — [Issues](https://github.com/vxcip/GemMatch/issues) · [里程碑](https://github.com/vxcip/GemMatch/milestones)
- **版本记录** — [CHANGELOG](CHANGELOG.md) · [迭代说明](docs/ITERATIONS.md) · [测试证据](docs/TEST_EVIDENCE.md)

## 当前交付（v4.1-ui）

第四版成品在第三版图形界面的基础上，加入 A01–A10 独立棋盘演示：

- **经典棋盘**：6×6 完整对局，点击/拖拽交换、提示、撤销、重开与模式切换。
- **同盘演示**：种子 1 的 6×6 布局，S01–S07 七组演示。
- **实例演示**：A01–A10 独立棋盘，自动播放交换、消除、下落并结算首轮；上一例/下一例循环切换。
- 核心算法为 C11；交互状态机为 C11；GDI+ 绘图层为 C++14；资源由 `.rc` 编入可执行文件。
- 附带 `gem_tests`、`gem_ui_tests`，以及保留的控制台 `gem_console`（`s` 预设 / `b` 自填独立棋盘）。

![月夜主菜单](docs/screenshots/v4_menu.jpg)

![第四版经典棋盘](docs/screenshots/v4_classic.jpg)

![第四版实例演示 A01](docs/screenshots/v4_demo_a01.jpg)

运行与构建说明见 [docs/V4_FINAL_README.md](docs/V4_FINAL_README.md)。发布页提供源码包：

```text
https://github.com/vxcip/GemMatch/releases/tag/v4.1-ui
```

## 版本迭代地图

| 版本 | 分支 / 标签 | 主要内容 | 状态 | 测试证据 |
| --- | --- | --- | --- | --- |
| v1.0 | `iteration/v1-core` / `v1.0` | 固定 6×6 棋盘核心算法、栈/队列/二叉树与测试基线 | 完成 | 9 条 PASS |
| v2.0 | `iteration/v2-boards` / `v2.0` | 独立棋盘模式、A01–A20 独立测试集、`b` 命令 | 完成 | 29 条 PASS |
| v3.0 | `iteration/v3-showcase` / `v3.0` | 6×6 同盘七组演示 S01–S07、`s` 命令 | 完成 | 45 条 PASS |
| v3.1-ui | `v3.1-ui` | 第三版图形界面成品（上一稳定版） | 完成 | 45 条核心 PASS + UI 测试 |
| v4.0 | `iteration/v4-demos` / `v4.0` | 控制台独立棋盘与同盘演示融合、A01–A10 预设 | 预研，Pre-release | 45 条 PASS |
| v4.1-ui | `main` / `release/v4-ui-final` / `v4.1-ui` | **第四版图形界面成品**：A01–A10 接入 GUI，当前交付 | **当前稳定版** | 45 条核心 PASS + 5 组 UI 测试（main） |

> **版本策略**：`main` 保持第四版图形界面成品稳定；`v4.0` 是控制台预研分支的预发布；`v3.1-ui` 保留为上一稳定成品。V5 的界面扩展和 Windows CI 作为后续 Issue 保留。

## 快速开始

### 图形界面（第四版成品）

需要 CMake 3.16+、支持 C11/C++14 的编译器，以及 Windows 资源编译器（MSVC 或 MinGW 工具链）：

```bash
cmake -S . -B build -DGEM_BUILD_GUI=ON
cmake --build build --config Release
```

在 CLion 中也可以直接打开含 `CMakeLists.txt` 的目录，选择 `gem_gui` 运行。启动后先进入主菜单，选择“开始游戏”打开经典棋盘。按 M 返回菜单可保留本次对局，退出程序后进度不保留。顶部模式按钮可切换“经典棋盘 / 同盘演示 / 实例演示”。

实例演示中：

- 点击“上一例 / 下一例”，或演示结束后按 `←` / `→` 循环切换；
- `R` 重新播放当前预设；A10 为直接扫描；
- 独立棋盘只演示首轮消除与下落，不补充新宝石；
- 提示、撤销与手动交换在实例演示模式下禁用。

只需要 C 语言核心/控制台时：

```bash
cmake -S . -B build -DGEM_BUILD_GUI=OFF
cmake --build build
```

### 测试

```bash
cmake -S . -B build -DGEM_BUILD_GUI=OFF
cmake --build build
ctest --test-dir build --output-on-failure
```

核心测试入口为 `gem_tests`，图形交互测试入口为 `gem_ui_tests`。各版本的具体测试结果见 [docs/TEST_EVIDENCE.md](docs/TEST_EVIDENCE.md)。

## 项目管理

- 看板：[GemMatch 迭代看板](https://github.com/users/vxcip/projects/1)（Todo / In Progress / Done）
- 里程碑：v1.0、v2.0、v3.0、v3.1、v4.0、v4.1、v5.0
- 当前已完成迭代的 Issue 已关闭；V5 的音效/特殊宝石、Windows CI 作为待办保留。
- 版本管理约定、标签体系和后续流程见 [docs/PROJECT_MANAGEMENT.md](docs/PROJECT_MANAGEMENT.md)。
- 课程建议的角色分工与当前维护说明见 [docs/ROLES.md](docs/ROLES.md)。

### 分支与标签

```text
main                     第四版图形界面成品 + 项目管理文档
release/v4-ui-final      第四版成品稳定分支
release/v3-ui-final      第三版成品稳定分支
iteration/v1-core        V1 固定棋盘核心
iteration/v2-boards      V2 独立棋盘
iteration/v3-showcase    V3 同盘演示
iteration/v4-demos       V4 实例演示与双模式控制台（预研）
```

标签：`v1.0`、`v2.0`、`v3.0`、`v3.1-ui`、`v4.0`、`v4.1-ui`。

## 仓库结构（main）

```text
.
├─ CMakeLists.txt               C11 核心 + C++14 GUI 工程
├─ gem.c / gem.h                核心算法
├─ boards.c / boards.h          独立棋盘解析与执行
├─ main.c                       控制台演示
├─ tests.c                      核心/独立棋盘/同盘测试
├─ ui.c / ui.h                  C11 交互状态机（含 A01–A10 演示）
├─ presets.c / presets.h        A01–A10 预设数据
├─ win_main.c                   Win32 窗口和输入
├─ draw.cpp / draw.h            GDI+ 绘制层
├─ ui_tests.c                   UI 输入与动画回归测试
├─ assets.rc / assets/          嵌入资源
├─ results.txt                  v4.1 核心测试结果
├─ ui-results.txt               v4.1 UI 测试结果
├─ docs/                        版本、项目管理、测试证据与测试报告
├─ .github/                     Issue 模板与核心 CI
├─ README.md
└─ CHANGELOG.md
```

V1–V4.0 的源码不堆叠在 `main` 目录中，而是分别保存在对应分支和标签，便于按版本追溯与比较。

## 测试与文档

| 文档 | 用途 |
| --- | --- |
| [docs/V4_FINAL_README.md](docs/V4_FINAL_README.md) | 第四版成品运行、模式与 A01–A10 说明 |
| [docs/ITERATIONS.md](docs/ITERATIONS.md) | 四轮迭代与两版图形界面成品的详细变更、限制和证据 |
| [docs/PROJECT_MANAGEMENT.md](docs/PROJECT_MANAGEMENT.md) | 里程碑、Issue、看板、标签、分支和发布流程 |
| [docs/TEST_EVIDENCE.md](docs/TEST_EVIDENCE.md) | 各版本测试命令、PASS 数量和结果文件 |
| [docs/ROLES.md](docs/ROLES.md) | 按课程建议划分的模块角色与维护说明 |
| [docs/V3_FINAL_README.md](docs/V3_FINAL_README.md) | 第三版成品的原始运行与设计说明 |

当前仓库用于课程项目展示与迭代管理；如需公开发布或再分发，请先由团队确认并补充适用的许可证。
