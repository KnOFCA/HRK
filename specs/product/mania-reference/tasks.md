# v0.1.4 任务计划

依据[规格](spec.md)、[设计](design.md)与[测试计划](test-plan.md)。缩写对应 PROD-MANIA。S1 已批准，TASK-001 完成。S2 已完成 TASK-002～004。S3 已完成 TASK-005～006 的集成与场景准备，S4 已完成 TASK-007，S5 已完成 TASK-008。2026-12-29 用户签收，见[归档记录](validation.md)。未发布。

| 任务编号 | 阶段 / 需求 | 依赖 | 计划位置与交付 | 完成依据 |
|---|---|---|---|---|
| PROD-MANIA-TASK-001 | S1 / 全部 | S1 批准记录见规格元数据 | 本目录、系统规格。冻结谱面、判定、逻辑中断、录制布局、容量、时序、显示与审批依据 | TEST-001，争议项有明确结论 |
| PROD-MANIA-TASK-002 | S2 / REQ-001 | 001 | src/games/mania、src/app、构建配置。模块装配、谱面编译、身份检查及双端样例资产计划 | TEST-002，AC-001 主机部分 |
| PROD-MANIA-TASK-003 | S2 / REQ-002、005 | 002 | src/games/mania、tests。Tap、轨道映射、和弦、计分与自动输入 | TEST-003，AC-002 |
| PROD-MANIA-TASK-004 | S2 / REQ-003、005 | 003 | src/games/mania、tests。Hold 状态、归属、取消、超时与混合谱面 AutoPlay | TEST-004，AC-003 |
| PROD-MANIA-TASK-005 | S3 / REQ-004、005 | 004 | src/interface/game、src/kernel/gameplay、replay、diagnostics、tools/input-trace。按评审结论接入控制、分支重建、兼容读写与工具 | TEST-005、006，AC-004 及重现对照 |
| PROD-MANIA-TASK-006 | S3 / REQ-001、006 | 005 | src/app/harmony、src/platform/harmony、src/games/mania。选择入口、绘制、节拍对应表及设备操作流程 | TEST-007，双端场景就绪 |
| PROD-MANIA-TASK-007 | S4 / 全部 | 006 | tests、tests/DEVICE.md、本目录。主机、真机、跨调度、双模块、故障和性能回归，汇总架构改动 | TEST-002～008，逐项核对 AC-001～006 |
| PROD-MANIA-TASK-008 | S5 / 全部 | 007 通过且明确签收 | 系统索引、本目录、变更记录、路线图与证据清单。登记版本、限制和签收依据 | 证据可追溯，发布状态单列 |
