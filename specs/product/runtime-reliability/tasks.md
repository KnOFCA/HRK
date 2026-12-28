# v0.1.2 任务计划

依据[规格](spec.md)和[设计](design.md)。TASK-001～008 已完成，v0.1.2 已签收，未发布。编号缩写均指本功能，验证方法见[测试计划](test-plan.md)。分项证据见[评审记录](validation.md)。

| 任务编号 | 需求 / 阶段 | 依赖 | 涉及路径及交付 | 完成依据 |
|---|---|---|---|---|
| PROD-RUNTIME-RELIABILITY-TASK-001 | REQ-001～005 / S1 | 本次用户授权（限 S1） | 本目录及系统规格。逐项审查风险、反例和兼容差异，定稿阈值、故障状态、追踪格式、预期夹具与审批记录 | TEST-001 PASS，S1 完成 |
| PROD-RUNTIME-RELIABILITY-TASK-002 | REQ-005 / S2 | 001 | tests、src/platform/headless、构建配置。建立可控时间和分阶段故障注入，记录旧实现对照与不可复现项 | TEST-002 PASS，固定调度见 [runtime_faults.cpp](../../../tests/runtime_faults.cpp) |
| PROD-RUNTIME-RELIABILITY-TASK-003 | REQ-001 / S3 | 002 | src/platform/harmony、src/kernel/gameplay、src/kernel/time、tools/input-trace/runner.h、tests。定位失败收尾、资源释放、重载、拒绝时保留平台输入及旧轨迹隔离 | TEST-003 PASS，AC-001 PASS |
| PROD-RUNTIME-RELIABILITY-TASK-004 | REQ-002 / S3 | 003 | src/kernel/time、src/kernel/gameplay、src/app/composition、src/platform/harmony、tests/runtime_faults.cpp。健康监测和 EOF 分界 | TEST-004 PASS，AC-002 PASS |
| PROD-RUNTIME-RELIABILITY-TASK-005 | REQ-003、004 / S3 | 003 | src/app、src/platform、src/interface/platform、src/kernel/gameplay、src/kernel/diagnostics、tests。命令清理边界、生命周期结果传递与启动失败保证 | TEST-005 / AC-003 PASS，TEST-006 生命周期分支 PASS |
| PROD-RUNTIME-RELIABILITY-TASK-006 | REQ-004、005 / S3 | 004、005 | src/kernel/diagnostics、gameplay、src/platform、tools/input-trace、Harmony 状态展示。统一故障报告、EOF 收尾及轨迹兼容 | TEST-006、007，AC-004、005 PASS |
| PROD-RUNTIME-RELIABILITY-TASK-007 | 全部 / S4 | 006 | tests、tests/DEVICE.md、验证记录。主机、真机、性能及历史回放回归，登记差异与限制 | TEST-002～008、AC-001～006 PASS |
| PROD-RUNTIME-RELIABILITY-TASK-008 | 全部 / S5 | 007 通过且明确签收 | 本目录、系统索引、变更记录、路线图及证据清单。关联真实版本与签收依据 | S5 PASS，[签收清单](../../../evidence/PROD-RUNTIME-RELIABILITY/2026-12-28-task008/manifest.json)，Accepted，未发布 |

若旧行为与假设不同，先记录实际路径和影响，调整规格并复审对应任务。不得通过改变历史期望消除差异。
