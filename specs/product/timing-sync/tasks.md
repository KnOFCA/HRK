# 任务与依赖

[需求表](spec.md)中的依赖与完成条件按顺序号引用。所有任务先运行失败断言再回归，验证入口见[测试计划](test-plan.md)。

| 任务 | 需求 | 工作 | 文件 | 测试编号 |
|---|---|---|---|---|
| PROD-TIMING-SYNC-TASK-001 | PROD-TIMING-SYNC-REQ-001 |  timing-baseline  | tests/timing_sync.cpp、CMakeLists.txt | 01 |
| PROD-TIMING-SYNC-TASK-002 | PROD-TIMING-SYNC-REQ-002 |  input-eof-reliability  | src/kernel/gameplay/session.{h,cpp}、tests/{runtime_faults,runtime_trace,input_trace_tests,calibration_tests}.cpp、tools/input-trace/{main.cpp,runner.h,trace.h} | 02, 03, 04, 05 |
| PROD-TIMING-SYNC-TASK-003 | PROD-TIMING-SYNC-REQ-003 |  clock-sampling  | src/kernel/time/estimator.h | 06, 07, 08 |
| PROD-TIMING-SYNC-TASK-004 | PROD-TIMING-SYNC-REQ-004 |  presentation-clock  | src/kernel/time/presentation.h | 07, 08, 09, 10, 11 |
| PROD-TIMING-SYNC-TASK-005 | PROD-TIMING-SYNC-REQ-005 |  frame-timing  | src/interface/platform/platform.h、src/kernel/gameplay/session.cpp | 12, 13 |
| PROD-TIMING-SYNC-TASK-006 | PROD-TIMING-SYNC-REQ-006 |  sync-diagnostics  | src/kernel/diagnostics/sync.h | 14 |
| PROD-TIMING-SYNC-TASK-007 | PROD-TIMING-SYNC-REQ-007 |  offset-calibration  | src/kernel/calibration/offset.h | 15, 16 |
| PROD-TIMING-SYNC-TASK-008 | PROD-TIMING-SYNC-REQ-008 |  timing-determinism  | tests/timing_sync.cpp、tests/check-runtime-trace.mjs、docs/developer/{session,extensions}.md | 13, 17, 18 |

TASK-008 复核补充：CMakeLists.txt 登记 tests/timing_review.cpp，独立构造边界样本与参考结果。先复现、按关联任务修复，再重跑两套主机构建及全量回归。

## 归档

2027-01-01，TASK-001 至 TASK-008 的内核范围均 DONE。逐项结果见[验证记录](validation.md)，范围见[签收记录](../../../docs/acceptance/timing-sync.md)。
