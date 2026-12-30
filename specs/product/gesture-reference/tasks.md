# v0.3.0 任务计划

编号缩写对应 PROD-GESTURE。依据[规格](spec.md)、[设计](design.md)及[测试计划](test-plan.md)。S1 已批准，S2 TASK-002～004 主机对照 PASS。用户已批准 S2，S3 TASK-005～006 集成检查 PASS。S3 已获批准，S4 TASK-007 的 AC-001～005 PASS，AC-006 真人辨识未通过，整体 FAIL。TASK-008 已完成[带阻塞项的 S5 阶段签收](../../../docs/acceptance/v0.3.0.md)与归档。AC-006 仍阻塞产品验收。

| 任务编号 | 阶段 / 需求 | 依赖 | 计划位置与交付 | 完成依据 |
|---|---|---|---|---|
| PROD-GESTURE-TASK-001 | S1 / 全部 | 本次分阶段迭代指令 | 本目录与系统规格。评审迁移范围、数据契约、时序、交互、预算和验证矩阵，登记审批依据 | TEST-001，S1 未决项已定稿 |
| PROD-GESTURE-TASK-002 | S2 / REQ-001 | 001 获批 | src/games/gesture、src/app、构建配置。第四模块、混合谱面加载、稳定身份与样例 | TEST-002，AC-001 主机部分 |
| PROD-GESTURE-TASK-003 | S2 / REQ-002、004 | 002 | 模块规则与 tests。Slide 检查点、触点仲裁、交叉、换手和取消 | TEST-003，AC-002 |
| PROD-GESTURE-TASK-004 | S2 / REQ-003、005 | 003 | 模块规则、自动输入与 tests。Flick、Trace、混合对象竞争、分数和 AutoPlay | TEST-004、005，AC-003 及自动输入对照 |
| PROD-GESTURE-TASK-005 | S3 / REQ-004、005 | 004 | src/app、src/kernel/gameplay、replay、diagnostics 与 tools/input-trace。审查接入点，完成逻辑中断、重建、策略隔离和故障回归 | TEST-006，AC-004、005 主机对照 |
| PROD-GESTURE-TASK-006 | S3 / REQ-001、006 | 005 | src/app/harmony、src/platform/harmony、模块绘制。切换、引导、操作反馈、结果及双端资产身份 | TEST-002、007，场景可操作 |
| PROD-GESTURE-TASK-007 | S4 / 全部 | 006 | tests、tests/DEVICE.md、本目录。执行真人、主机、真机、性能与四模块回归，汇总迁移差距 | TEST-002～008，逐项核对 AC-001～006 |
| PROD-GESTURE-TASK-008 | S5 / 全部 | 007 验证记录及用户明确批准保留 AC-006 的阶段签收 | 本目录、系统索引、变更记录、路线图与证据清单。归档真实版本、验收依据、限制与签收 | 证据可追溯，单列发布状态 |

路径为影响分析范围。现有接口可满足时保持不变。前版 Mania 可读性阻塞项独立复测。
