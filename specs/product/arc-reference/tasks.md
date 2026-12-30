# v0.2.0 任务计划

本目录编号缩写对应 PROD-ARC。依据[规格](spec.md)、[设计](design.md)及[测试计划](test-plan.md)。TASK-001 已批准，TASK-002～004 已完成主机部分。TASK-005～006 已接入双端，验证范围见记录。TASK-007 已完成，S4 六项验收通过。TASK-008 于 2026-12-30 完成 S5 签收归档，未发布。

| 任务编号 | 阶段 / 需求 | 依赖 | 计划位置及交付 | 完成依据 |
|---|---|---|---|---|
| PROD-ARC-TASK-001 | S1 / 全部 | 本轮分阶段迭代指令 | 本目录与系统规格。评审迁移范围、判定反例、数据预算、3D 接口、设备基线、工具兼容及审批记录 | TEST-001，S1 基线获批后方可进入 S2 |
| PROD-ARC-TASK-002 | S2 / REQ-001 | 001 | src/games/arc、src/app、构建配置。第三模块选择、加载器、校验、稳定身份和独立样例 | TEST-002，AC-001 主机部分 |
| PROD-ARC-TASK-003 | S2 / REQ-002、005 | 002 | src/games/arc、tests。整数插值、离散跟踪、超时队列、计分与 AutoPlay | TEST-003，AC-002 及自动输入对照 |
| PROD-ARC-TASK-004 | S2 / REQ-003、005 | 003 | 规则模块、src/kernel/gameplay、replay 与 tests。双指交叉、中断、分支重建及校验边界 | TEST-004、005 主机部分，AC-003 |
| PROD-ARC-TASK-005 | S3 / REQ-004 | 004 | src/interface/render、src/kernel/render、src/platform、模块绘制。按批准方案实现几何、深度、裁剪、资源恢复和主机摘要 | TEST-006，投影对照与旧绘制兼容 |
| PROD-ARC-TASK-006 | S3 / REQ-001、004、005 | 005 | src/app/harmony、src/platform/harmony、src/kernel/diagnostics、tools/input-trace。局前说明、状态及结算、工具与三模块入口 | TEST-002、005、006、007 集成部分 |
| PROD-ARC-TASK-007 | S4 / 全部 | 006 | tests、tests/DEVICE.md、本目录。主机、设备、真人与性能回归，汇总迁移差距与架构改动 | TEST-002～008，逐项核对 AC-001～006 |
| PROD-ARC-TASK-008 | S5 / 全部 | 007 通过且明确签收 | 本目录、系统索引、变更记录、路线图和证据清单。归档真实版本、签收依据和未验证能力 | 证据可追溯，发布状态单列 |

前版 [Mania 反馈 AC-006](../mania-feedback/validation.md) 保持独立跟踪。不得将本版本的真人结果填入前版，也不因前版尚未复测而推迟独立的方案评审。
