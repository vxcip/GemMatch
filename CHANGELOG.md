# Changelog

本文件记录宝石消消乐项目的版本迭代。历史版本于 2026-12-27 导入 GitHub 并建立分支、标签与 Release；日期表示仓库发布日期，内部开发轮次以“迭代 1—4”标识。

## [v3.1-ui] — 2026-12-27

### Added
- 第三版图形界面成品：C11 交互状态机（`ui.c`/`ui.h`）、Win32 窗口（`win_main.c`）、C++14 GDI+ 绘图层（`draw.cpp`/`draw.h`）。
- 资源嵌入：`assets.rc`、`assets/jewels.png`、`assets/valley.png`。
- 鼠标点击/拖拽、键盘选格、提示、撤销、重开、经典/同盘模式切换。
- 交换、消除、下落、补充、无效交换的逐帧动画与输入锁定。
- `ui_tests.c` 输入与动画回归测试。
- GitHub 项目管理：分支、标签、里程碑、Issue、Projects 看板、Release、CI 与文档。

### Validation
- `gem_tests`：45 条 PASS，`ALL PASSED`。
- `gem_ui_tests`：输入、7 组同盘动画、无可行走法/历史上限测试，`ALL UI TESTS PASSED`。

## [v4.0] — 2026-12-27（预发布）

### Added
- 在控制台中融合 V2 的独立棋盘与 V3 的同盘演示。
- A01–A10 十个预设操作，支持 `s` + 编号调用。
- `十例演示输入.txt`、`十例手填输入.txt` 及对应实录。

### Notes
- 位于 `iteration/v4-demos`，作为并行预研版本保留；不合并进 `main` 的图形界面稳定成品。

## [v3.0] — 2026-12-27

### Added
- 6×6 同盘七组演示 S01–S07，覆盖三连、级联、四连、五连、T 形、四条边界与无效交换。
- 同盘测试实录与测试文档。

### Validation
- 9 条核心测试 + 16 组同盘检查 + 20 个独立棋盘用例，共 45 条 PASS。

## [v2.0] — 2026-12-27

### Added
- 独立棋盘模式、`boards.c`/`boards.h`、A01–A20 测试集。
- 控制台 `b` 命令；自定义棋盘文件解析与回归。

### Validation
- 9 条核心测试 + 20 个独立棋盘用例，共 29 条 PASS。

## [v1.0] — 2026-12-27

### Added
- 固定 6×6 棋盘核心算法：匹配扫描、消除、下落补充、级联、计分。
- 撤销栈、循环队列、二叉排序树提示。
- 9 项核心回归测试。

### Validation
- `results.txt`：9 条 PASS，`ALL PASSED`。

## 版本约定

- 功能提交：`feat(scope): ...`
- 修复提交：`fix(scope): ...`
- 文档提交：`docs: ...`
- 版本标签：`v1.0`、`v2.0`、`v3.0`、`v3.1-ui`、`v4.0`
