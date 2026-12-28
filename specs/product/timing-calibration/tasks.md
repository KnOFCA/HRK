# v0.1.3 任务计划

S1～S5 / TASK-001～008 已完成。主机与真机验证通过，用户已签收并完成[归档](validation.md)，未发布。本文编号缩写以 PROD-TIMING-CALIBRATION 为前缀。依据[规格](spec.md)、[设计](design.md)和[测试计划](test-plan.md)。每个阶段结束后等待用户指令。

| 任务编号 | 阶段 / 需求 | 依赖 | 计划改动与交付 | 完成依据 |
|---|---|---|---|---|
| PROD-TIMING-CALIBRATION-TASK-001 | S1 / 全部 | 本轮用户授权 S1 | 本目录与系统规格。冻结时间域、配置和轨迹契约、首尾边界、采集预算、设备对照方案与审批依据 | TEST-001，未决决策有明确结论 |
| PROD-TIMING-CALIBRATION-TASK-002 | S2 / REQ-001、002 | 001 | src/kernel/diagnostics、src/kernel/gameplay、src/app、src/platform/harmony、tools/harmony、tools/input-trace、tests 及 CMakeLists.txt。建立时钟和事件测量、离线统计及默认配置对照 | TEST-002、003 的合成部分 |
| PROD-TIMING-CALIBRATION-TASK-003 | S3 / REQ-003 | 002 | src/app/harmony、src/platform/harmony、src/app/composition.cpp。节拍试校、建议值、设置草稿与确认快照 | TEST-004，AC-003 |
| PROD-TIMING-CALIBRATION-TASK-004 | S3 / REQ-004 | 003 | src/kernel/gameplay、src/kernel/time、渲染入口。校正判定与显示时间、排序水位及边界处理 | TEST-005，AC-004 |
| PROD-TIMING-CALIBRATION-TASK-005 | S3 / REQ-002、005 | 002、004 | src/platform/harmony、src/kernel/gameplay、src/kernel/diagnostics。提示绘制、撤销、溢出及关联采样 | TEST-003、006 的功能对照 |
| PROD-TIMING-CALIBRATION-TASK-006 | S3 / REQ-004、006 | 004、005 | src/kernel/diagnostics、tools/input-trace、tests。复用原 Headless 注入后端。策略隔离、严格解析与跨版本重现 | TEST-007，兼容矩阵逐项核对 |
| PROD-TIMING-CALIBRATION-TASK-007 | S4 / 全部 | 006 | tests、tests/DEVICE.md、本目录验证记录。主机与真机矩阵、延迟报告、性能和历史回归 | TEST-002～008，AC-001～006 逐项核验 |
| PROD-TIMING-CALIBRATION-TASK-008 | S5 / 全部 | 007 通过且用户明确签收 | 本目录、系统索引、路线图、变更记录和证据清单。关联实际版本、限制与审批 | 归档可追溯，签收与发布分开记录 |
