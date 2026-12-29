# v0.1.4fix 任务计划

依据[规格](spec.md)、[设计](design.md)及[测试计划](test-plan.md)。缩写前缀为 PROD-MANIA-FEEDBACK。按后续授权记录 S5 阶段签收。001～006 已实施，007 待复测 AC-006，008 已归档[阶段签收记录](../../../docs/acceptance/v0.1.4fix.md)，完整验收仍依赖 007。

| 任务编号 | 阶段 / 需求 | 依赖 | 位置与交付 | 完成依据 |
|---|---|---|---|---|
| PROD-MANIA-FEEDBACK-TASK-001 | S1 / 全部 | 本次授权 | 本目录与系统规格。冻结调查方法、原因分类、开关、接口、资源和设备验收标准 | TEST-001，评审与批准记录 |
| PROD-MANIA-FEEDBACK-TASK-002 | S2 / REQ-007 | 001 | investigation.md、历史录制、Headless 工具。复现两局并补齐八项事件链，保留未知项 | TEST-002，AC-007 |
| PROD-MANIA-FEEDBACK-TASK-003 | S2 / REQ-002、003 | 002 | src/games/mania、tests。派生规则状态和逐对象原因，建立主机对照 | TEST-003，AC-003 |
| PROD-MANIA-FEEDBACK-TASK-004 | S3 / REQ-002、004 | 003 | Mania 绘制与会话边界。持有标记、终态提示、控制清理与分支重建 | TEST-004、005，AC-002、004 |
| PROD-MANIA-FEEDBACK-TASK-005 | S3 / REQ-001、003 | 004 | src/app/harmony、src/platform/harmony。说明、演示入口、开关、明细及重试 | TEST-006，AC-001、003 |
| PROD-MANIA-FEEDBACK-TASK-006 | S3 / REQ-005 | 005 | tests、回放与诊断工具。双模块、历史数据、开关等价和资源对照 | TEST-007，AC-005 主机部分 |
| PROD-MANIA-FEEDBACK-TASK-007 | S4 / 全部 | 006 | tests/DEVICE.md、本目录。真人对照、真机性能、首次失败与复测记录 | TEST-002～008，逐项核对七项 AC |
| PROD-MANIA-FEEDBACK-TASK-008 | S5 / 全部 | 007 通过且明确签收 | 本目录、系统索引、变更记录、路线图及证据清单 | 归档可追溯，单列发布状态 |
