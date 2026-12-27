# 测试证据

所有测试结果均来自仓库中的实际输出文件；历史版本结果保存在对应标签/分支，`main` 保存第四版成品与项目管理资料。

## 结果汇总

| 版本 | 分支/标签 | 测试入口 | 结果 | 证据文件 |
| --- | --- | --- | --- | --- |
| v1.0 | `v1.0` | `gem_tests` | 9 条 PASS，`ALL PASSED` | [results.txt](https://github.com/vxcip/GemMatch/blob/v1.0/results.txt) |
| v2.0 | `v2.0` | `gem_tests`（核心 + 独立棋盘） | 29 条 PASS，`ALL PASSED` | [results.txt](https://github.com/vxcip/GemMatch/blob/v2.0/results.txt) |
| v3.0 | `v3.0` | `gem_tests`（核心 + 同盘 + 独立棋盘） | 45 条 PASS，`ALL PASSED` | [results.txt](https://github.com/vxcip/GemMatch/blob/v3.0/results.txt) |
| v3.1-ui | `v3.1-ui` | `gem_tests` / `gem_ui_tests` | 45 条 PASS + UI 测试通过 | [results.txt](https://github.com/vxcip/GemMatch/blob/v3.1-ui/results.txt) |
| v4.0 | `v4.0` | `gem_tests` | 45 条 PASS，`ALL PASSED` | [results.txt](https://github.com/vxcip/GemMatch/blob/v4.0/results.txt) |
| **v4.1-ui** | `main` | `gem_tests` | **45 条 PASS，`ALL PASSED`** | [results.txt](../results.txt) |
| **v4.1-ui** | `main` | `gem_ui_tests` | **5 组输出，`ALL UI TESTS PASSED`** | [ui-results.txt](../ui-results.txt) |

`main` 的 UI 测试包含：

```text
PASS pointer, keyboard, bounds, selection, drag, hint, undo, replay, modes
PASS 7 showcase groups (16 moves), animation phases, lock and scoring
PASS no moves and history limit
PASS A01-A10 demo mode, auto animation, wrap and restart
PASS start menu, match preview, rules, input isolation, resume, undo, demo and exit
ALL UI TESTS PASSED
```

## 测试命令

在仓库根目录：

```bash
cmake -S . -B build -DGEM_BUILD_GUI=OFF
cmake --build build
ctest --test-dir build --output-on-failure
```

也可以单独运行：

- 核心与独立棋盘：`gem_tests`
- 第四版图形交互逻辑：`gem_ui_tests`
- 控制台演示：`gem_console`（`s` 同盘/A01–A10、`b` 独立棋盘、`h` 提示、`u` 撤销等）

## 测试覆盖摘要

- **核心**：无效交换、交叉匹配、级联、边界格、撤销/重放、栈/队列、二叉排序树提示。
- **独立棋盘**：A01–A20，覆盖三连、四连、五连、T 形、越界、既有匹配、无匹配回滚等。
- **同盘演示**：S01–S07，覆盖三连、连续级联、四连、五连、T 形、四条边界、相邻无匹配。
- **实例演示**：A01–A10，覆盖自动交换/扫描、消除、下落、首轮计分、循环切换与重开。
- **图形交互**：点击/拖拽输入、动画阶段、动画期间锁定、失败回滚、无可行走法与历史上限。
- **自动化**：`.github/workflows/core-ci.yml` 在 Ubuntu runner 上配置、构建并运行 CTest（GUI 关闭）。

## 注意

- `results.txt` 是核心/棋盘/同盘测试输出；`ui-results.txt` 是第四版 `gem_ui_tests` 的实际输出。
- GUI 的窗口绘制本身需要 Windows/GDI+ 环境，不在 Linux CI 中运行。
- 第三版成品附带 `docs/宝石消消乐_6x6同盘七组测试.pdf` 与 `.docx`；第四版图形界面说明见 `docs/V4_FINAL_README.md`。
