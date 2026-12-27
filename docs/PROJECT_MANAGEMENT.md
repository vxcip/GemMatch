# 项目管理说明

## 目标与当前状态

- 仓库：<https://github.com/vxcip/GemMatch>
- 当前稳定交付：`v4.1-ui`（第四版图形界面成品）
- 上一稳定版本：`v3.1-ui`（第三版图形界面成品）
- 预研版本：`v4.0`（控制台双模式，位于 `iteration/v4-demos`）
- 项目看板：<https://github.com/users/vxcip/projects/1>

## 里程碑

| 里程碑 | 状态 | 说明 |
| --- | --- | --- |
| [v1.0 核心算法基线](https://github.com/vxcip/GemMatch/milestone/1) | Closed | 固定棋盘、核心算法与 9 项测试 |
| [v2.0 独立棋盘测试](https://github.com/vxcip/GemMatch/milestone/2) | Closed | 独立棋盘与 A01–A20 |
| [v3.0 同盘七组演示](https://github.com/vxcip/GemMatch/milestone/3) | Closed | 同盘 S01–S07 |
| [v3.1 图形界面成品](https://github.com/vxcip/GemMatch/milestone/4) | Closed | GUI 成品、资源、UI 测试与项目管理文档 |
| [v4.0 十例演示与双模式](https://github.com/vxcip/GemMatch/milestone/5) | Closed | A01–A10 控制台预研 |
| [v4.1 第四版图形界面成品](https://github.com/vxcip/GemMatch/milestone/7) | Closed | A01–A10 接入 GUI，实例演示模式与 UI 回归 |
| [v5.0 后续迭代](https://github.com/vxcip/GemMatch/milestone/6) | Open | 音效/特殊宝石、Windows CI |

## Issue 台账

| 编号 | 任务 | 里程碑 | 状态 |
| --- | --- | --- | --- |
| [#1](https://github.com/vxcip/GemMatch/issues/1) | V1.0 核心算法基线 | v1.0 | Closed |
| [#2](https://github.com/vxcip/GemMatch/issues/2) | V2.0 独立棋盘与 A01–A20 | v2.0 | Closed |
| [#3](https://github.com/vxcip/GemMatch/issues/3) | V3.0 同盘七组演示 | v3.0 | Closed |
| [#4](https://github.com/vxcip/GemMatch/issues/4) | V3.1 图形界面成品 | v3.1 | Closed |
| [#5](https://github.com/vxcip/GemMatch/issues/5) | V4.0 十例演示与双模式 | v4.0 | Closed |
| [#6](https://github.com/vxcip/GemMatch/issues/6) | GitHub 仓库、标签、Issue、看板 | v3.1 | Closed |
| [#7](https://github.com/vxcip/GemMatch/issues/7) | 迭代记录、项目管理与测试证据 | v3.1 | Closed |
| [#8](https://github.com/vxcip/GemMatch/issues/8) | 图形界面接入独立棋盘与十例演示 | v5.0 | Closed（由 v4.1 完成） |
| [#9](https://github.com/vxcip/GemMatch/issues/9) | V5 音效与特殊宝石 | v5.0 | Open |
| [#10](https://github.com/vxcip/GemMatch/issues/10) | V5 Windows 构建与回归测试工作流 | v5.0 | Open |
| [#11](https://github.com/vxcip/GemMatch/issues/11) | V4.1 第四版图形界面成品 | v4.1 | Closed |

## 分支与发布策略

- `main`：第四版图形界面成品，附带项目管理文档。
- `release/v4-ui-final`：第四版成品稳定分支。
- `release/v3-ui-final`：第三版成品稳定分支。
- `iteration/v1-core`、`iteration/v2-boards`、`iteration/v3-showcase`：历史迭代快照。
- `iteration/v4-demos`：V4 控制台预研分支，不合并进图形界面主线。
- 标签：`v1.0`、`v2.0`、`v3.0`、`v3.1-ui`、`v4.0`、`v4.1-ui`。
- Releases：`v4.1-ui` 为 Latest；`v4.0` 为 Pre-release；旧版本保留归档发布。

## 标签体系

| 标签 | 用途 |
| --- | --- |
| `version/v1.0` … `version/v5.0` | 所属迭代 |
| `area/core`、`area/ui`、`area/integration`、`area/test`、`area/docs`、`area/demo` | 工作领域 |
| `type/feature`、`type/enhancement`、`type/docs`、`type/test` | 任务类型 |
| `status/backlog`、`status/in-progress`、`status/done` | 看板状态 |

## 工作流程

1. 每个版本/功能先在 Issue 中明确目标、验收标准和证据。
2. 从对应迭代分支或 `main` 新建 `feat/<issue>-...` 分支开发；小改动可直接提交并关联 Issue。
3. 提交使用 `feat(scope): ...`、`fix(scope): ...`、`docs: ...` 格式。
4. 运行 `gem_tests`、`gem_ui_tests` 与 CTest；将结果写入 Issue。
5. 在 Project 看板中把任务从 Todo 移到 In Progress，验证后移到 Done。
6. 里程碑完成、版本冻结后打标签并创建 Release；发布说明引用测试证据。

历史版本（V1–V4.0、V3.1）是本次导入时固化的快照；后续工作按上述流程在 Issue/分支中继续。

## 已知风险与待办

- 音效与特殊宝石尚未实现（#9）。
- Windows GUI 自动构建与 UI 测试的 CI 尚未配置（#10）；当前 CI 只覆盖 C 核心/棋盘/同盘/UI 逻辑。
- 图形界面最终二进制需在 Windows 上自行构建。Release 提供源码；构建环境说明见 `docs/V4_FINAL_README.md`。

## 项目角色

见 [ROLES.md](ROLES.md)。
