# 角色与模块分工

当前仓库由 [@vxcip](https://github.com/vxcip) 维护，负责历史版本导入、第四版图形界面完成、文档整理与 GitHub 项目管理。课程建议 3–4 人团队按以下模块分工；团队成员添加为 GitHub 协作者后，可在 Issues 中指派具体负责人，并在 Project 看板中拖动任务。

| 课程角色 | 主要职责 | 主要文件/目录 | 相关标签 |
| --- | --- | --- | --- |
| 核心算法 | 棋盘、匹配、消除、下落、级联、撤销栈、队列、提示树 | `gem.c`、`gem.h`、`boards.c`、`boards.h` | `area/core` |
| 交互实现 | 选格、交换、动画时钟、提示、撤销、重开、模式切换、实例演示 | `ui.c`、`ui.h`、`presets.c`、`win_main.c`、`draw.cpp` | `area/ui` |
| 工程集成 | CMake、资源嵌入、构建流程、CI、发布包 | `CMakeLists.txt`、`assets.rc`、`.github/workflows` | `area/integration` |
| 测试与文档 | 测试用例、回归记录、测试报告、版本说明 | `tests.c`、`ui_tests.c`、`results.txt`、`ui-results.txt`、`docs/` | `area/test`、`area/docs` |
| 项目管理 | 里程碑、Issue、Project 看板、分支/标签、发布与答辩材料 | GitHub Issues、Projects、Releases、`CHANGELOG.md` | `area/docs` |

## 当前分工状态

- 已完成 V1–V4.1 与 V3.1/V4.1 两版图形界面成品；相关 Issue 已关闭，其中 V4.1 见 #11，原 V5 界面接入任务 #8 也已完成。
- V5 的 #9（音效与特殊宝石）与 #10（Windows CI）开放，供团队继续认领。
- 个人贡献说明可在答辩材料中按 GitHub 提交、Issue、代码模块和测试记录补充。
