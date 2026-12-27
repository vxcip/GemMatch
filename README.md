# 宝石消消乐（GemMatch）

北京交通大学计算机学院《数据结构综合实训》专题 06 项目。项目以宝石消消乐为案例，完成从核心算法、独立棋盘、同盘演示到 Windows 图形界面成品的多轮迭代，并使用 GitHub 管理版本、任务和发布。

[![Core CI](https://github.com/vxcip/GemMatch/actions/workflows/core-ci.yml/badge.svg?branch=main)](https://github.com/vxcip/GemMatch/actions/workflows/core-ci.yml)

- **当前交付：第三版图形界面成品 `v3.1-ui`** — [Release](https://github.com/vxcip/GemMatch/releases/tag/v3.1-ui)
- **项目看板** — [GemMatch 迭代看板](https://github.com/users/vxcip/projects/1)
- **任务与缺陷** — [Issues](https://github.com/vxcip/GemMatch/issues) · [里程碑](https://github.com/vxcip/GemMatch/milestones)
- **版本记录** — [CHANGELOG](CHANGELOG.md) · [迭代说明](docs/ITERATIONS.md) · [测试证据](docs/TEST_EVIDENCE.md)

## 当前交付（v3.1-ui）

第三版成品是一个 Windows 图形界面游戏：

- 棋盘为 6×6，颜色为 R、G、Y、B、P；支持点击/拖拽交换、提示、撤销、重开与模式切换。
- 核心算法为 C11；交互状态机为 C11；GDI+ 绘图层为 C++14；资源由 `.rc` 编入可执行文件。
- 消除、下落、补充和无效交换均按 `Report` 快照播放动画，动画期间锁定输入。
- 附带 `gem_tests` 与 `gem_ui_tests` 回归测试。

运行与构建说明见 [docs/V3_FINAL_README.md](docs/V3_FINAL_README.md)。发布页提供源码包：

```text
https://github.com/vxcip/GemMatch/releases/tag/v3.1-ui
```

## 版本迭代地图

| 版本 | 分支 / 标签 | 主要内容 | 状态 | 测试证据 |
| --- | --- | --- | --- | --- |
| v1.0 | `iteration/v1-core` / `v1.0` | 固定 6×6 棋盘核心算法：匹配、消除、下落、级联、撤销栈、循环队列、二叉排序树提示 | 完成 | 9 条 PASS |
| v2.0 | `iteration/v2-boards` / `v2.0` | 独立棋盘模式、A01–A20 独立测试集、`b` 命令 | 完成 | 29 条 PASS |
| v3.0 | `iteration/v3-showcase` / `v3.0` | 6×6 同盘七组演示 S01–S07、`s` 命令 | 完成 | 45 条 PASS |
| v3.1-ui | `main` / `release/v3-ui-final` / `v3.1-ui` | 图形界面成品：输入、动画、GDI+、资源嵌入、UI 测试 | **当前交付** | 45 条核心 PASS + UI 测试 |
| v4.0 | `iteration/v4-demos` / `v4.0` | 融合独立棋盘与同盘演示，增加 A01–A10 预设；控制台版本 | 预研完成，并行保留 | 45 条 PASS |

> **版本策略**：`main` 保持第三版图形界面成品稳定；V4 是控制台方向的并行预研分支，暂不合并进图形界面主线。V4 以预发布（Pre-release）方式发布，最新稳定发布仍为 `v3.1-ui`。

## 快速开始

### 图形界面（第三版成品）

需要 CMake 3.16+、支持 C11/C++14 的编译器，以及 Windows 资源编译器（MSVC 或 MinGW 工具链）：

```bash
cmake -S . -B build -DGEM_BUILD_GUI=ON
cmake --build build --config Release
```

在 CLion 中也可以直接打开含 `CMakeLists.txt` 的目录，选择 `gem_gui` 运行。只需要 C 语言核心/控制台时：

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
- 里程碑：v1.0、v2.0、v3.0、v3.1、v4.0、v5.0
- 当前已完成迭代的 Issue 已关闭；V5 的界面接入、音效/特殊宝石、Windows CI 作为待办保留。
- 版本管理约定、标签体系和后续流程见 [docs/PROJECT_MANAGEMENT.md](docs/PROJECT_MANAGEMENT.md)。
- 课程建议的角色分工与当前维护说明见 [docs/ROLES.md](docs/ROLES.md)。

### 分支与标签

```text
main                     第三版图形界面成品 + 项目管理文档
release/v3-ui-final      第三版成品稳定分支
iteration/v1-core        V1 固定棋盘核心
iteration/v2-boards      V2 独立棋盘
iteration/v3-showcase    V3 同盘演示
iteration/v4-demos       V4 十例演示与双模式控制台（预研）
```

标签：`v1.0`、`v2.0`、`v3.0`、`v3.1-ui`、`v4.0`。

## 仓库结构（main）

```text
.
├─ CMakeLists.txt               C11 核心 + C++14 GUI 工程
├─ gem.c / gem.h                核心算法
├─ boards.c / boards.h          独立棋盘解析与执行
├─ main.c                       控制台演示
├─ tests.c                      核心/独立棋盘/同盘测试
├─ ui.c / ui.h                  C11 交互状态机
├─ win_main.c                   Win32 窗口和输入
├─ draw.cpp / draw.h            GDI+ 绘制层
├─ ui_tests.c                   UI 输入与动画回归测试
├─ assets.rc / assets/          嵌入资源
├─ results.txt                  v3.1 核心测试结果
├─ docs/                        版本、项目管理、测试证据与测试报告
├─ .github/                     Issue 模板与核心 CI
├─ README.md
└─ CHANGELOG.md
```

V1–V4 的源码不堆叠在 `main` 目录中，而是分别保存在对应分支和标签，便于按版本追溯与比较。

## 测试与文档

| 文档 | 用途 |
| --- | --- |
| [docs/ITERATIONS.md](docs/ITERATIONS.md) | 四轮迭代与 V3 成品的详细变更、限制和证据 |
| [docs/PROJECT_MANAGEMENT.md](docs/PROJECT_MANAGEMENT.md) | 里程碑、Issue、看板、标签、分支和发布流程 |
| [docs/TEST_EVIDENCE.md](docs/TEST_EVIDENCE.md) | 各版本测试命令、PASS 数量和结果文件 |
| [docs/ROLES.md](docs/ROLES.md) | 按课程建议划分的模块角色与维护说明 |
| [docs/V3_FINAL_README.md](docs/V3_FINAL_README.md) | 第三版成品的原始运行与设计说明 |

当前仓库用于课程项目展示与迭代管理；如需公开发布或再分发，请先由团队确认并补充适用的许可证。
