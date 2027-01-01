# 主机测试

在仓库根目录配置 cmake -S . -B build/sync，执行 cmake --build build/sync --config Debug -j 8 和 ctest --test-dir build/sync -C Debug --output-on-failure。聚焦测试运行 build/sync/Debug/hrk_timing_sync.exe 加下表用例名。保留原 CTest 的 FIFO、LegacyTrace、回放、故障和校准对照。另跑 bash tools/sdd/check.sh。实机和独立审查见[规格](spec.md) §6–7。

| 测试 | 验收 | tests/timing_sync.cpp |
|---|---|---|
| PROD-TIMING-SYNC-TEST-001 | PROD-TIMING-SYNC-AC-001 | AC01 |
| PROD-TIMING-SYNC-TEST-002 | PROD-TIMING-SYNC-AC-002 | AC02 |
| PROD-TIMING-SYNC-TEST-003 | PROD-TIMING-SYNC-AC-003 | AC03 |
| PROD-TIMING-SYNC-TEST-004 | PROD-TIMING-SYNC-AC-004 | AC04 |
| PROD-TIMING-SYNC-TEST-005 | PROD-TIMING-SYNC-AC-005 | AC05 |
| PROD-TIMING-SYNC-TEST-006 | PROD-TIMING-SYNC-AC-006 | AC06 |
| PROD-TIMING-SYNC-TEST-007 | PROD-TIMING-SYNC-AC-007 | AC07 |
| PROD-TIMING-SYNC-TEST-008 | PROD-TIMING-SYNC-AC-008 | AC08 |
| PROD-TIMING-SYNC-TEST-009 | PROD-TIMING-SYNC-AC-009 | AC09 |
| PROD-TIMING-SYNC-TEST-010 | PROD-TIMING-SYNC-AC-010 | AC10 |
| PROD-TIMING-SYNC-TEST-011 | PROD-TIMING-SYNC-AC-011 | AC11 |
| PROD-TIMING-SYNC-TEST-012 | PROD-TIMING-SYNC-AC-012 | AC12 |
| PROD-TIMING-SYNC-TEST-013 | PROD-TIMING-SYNC-AC-013 | AC13 |
| PROD-TIMING-SYNC-TEST-014 | PROD-TIMING-SYNC-AC-014 | AC14 |
| PROD-TIMING-SYNC-TEST-015 | PROD-TIMING-SYNC-AC-015 | AC15 |
| PROD-TIMING-SYNC-TEST-016 | PROD-TIMING-SYNC-AC-016 | AC16 |
| PROD-TIMING-SYNC-TEST-017 | PROD-TIMING-SYNC-AC-017 | AC17 |
| PROD-TIMING-SYNC-TEST-018 | PROD-TIMING-SYNC-AC-018 | AC18 |

## 独立复核

逐组单独执行 hrk_timing_sync AC01 至 AC18。另用 tests/timing_review.cpp 和独立设备模型，不依赖原 Fixture。固定回放和预期判定对照 AC01，以规则消费记录复核 AC02–05，采样异常与生命周期复核 AC06–08，解析解和提交下限复核 AC09–12，跨绘制次数的正式状态对照 AC13、17、18，滑窗及精确分数边界复核 AC14–16。运行 ctest --test-dir build/sync -C Debug -R hrk_timing_review --output-on-failure，另测 Release。两套测试均纳入全量回归。
