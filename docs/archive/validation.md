# v0.1.1 至 v0.3.0 阶段验证摘要

原载根目录 VALIDATION.md，按原顺序保留。待执行、NotRun 等描述仅对应记录时点。各版本最终结果见[验证索引](../../VALIDATION.md)。


2026-12-30 [v0.3.0 验证记录](../../specs/product/gesture-reference/validation.md)已登记 S3 批准与 S4 检查。AC-001～005 PASS，AC-006 真人辨识未通过，整体 FAIL。[S5 阶段已签收](../../docs/acceptance/v0.3.0.md)，AC-006 仍为开放阻塞项。历史签收与阻塞项仍归原版本。

2026-12-30 [v0.2.0 Arc 验证记录](../../specs/product/arc-reference/validation.md)已完成 S4 六项验收，第二轮真人录制与 500 次对照一致。S5 已签收归档，未发布。见[签收清单](../../evidence/PROD-ARC/2026-12-30-task008/manifest.json)。前版阻塞项保留在原记录中。

2026-12-29 [v0.1.4fix 验证记录](../../specs/product/mania-feedback/validation.md)记录主机回归、旧录制复现和真机采样。真人报告反馈难以看清，AC-006 仍为 BLOCKED，S5 已带阻塞项签收。

2026-12-29 [v0.1.4 S5 签收](../../specs/product/mania-reference/validation.md)完成。AC-001～006 PASS，已签收，未发布。见[归档清单](../../evidence/PROD-MANIA/2026-12-29-task008/manifest.json)。

2026-12-29 [v0.1.4 S4 验证](../../specs/product/mania-reference/validation.md)通过。Windows Debug、Release 和 Linux sanitizer 各 14/14。DAL-W20 双模块 60 秒采样达到门限，120 Hz 请求后实际为 60 Hz。

2026-12-29 [v0.1.4 S3 集成验证](../../specs/product/mania-reference/validation.md)通过 Windows Debug、Release 各 14/14，完成标准和注入采集 HAP 构建及包内样例核验。未进行真机验收。

2026-12-28 [v0.1.4 Mania 验证记录](../../specs/product/mania-reference/validation.md)已记录 S1 批准及 S2 主机验证，两种构建各 12/12，整体验收 NotRun。旧版签收不计入本轮验证。

2026-12-28 [v0.1.3 验证记录](../../specs/product/timing-calibration/validation.md)记录 S1 评审、S2 零配置对照、S3 实现及 S4 主机与真机验证。AC-001～006 PASS，用户已签收，S5 归档完成，未发布。历史签收结果仅用于对应版本。

2026-12-27 [v0.1.2 运行时可靠性](../../specs/product/runtime-reliability/validation.md)TASK-001 / TEST-001 静态评审与 TASK-002 / TEST-002 主机旧行为对照 PASS。TASK-003 / TEST-003 定位恢复和 AC-001 PASS。TASK-004 / TEST-004 时钟健康监测及 AC-002 PASS。TASK-005 / TEST-005、AC-003 及 TEST-006 生命周期分支 PASS。2026-12-28 TASK-006 / TEST-006～007、AC-004～005 PASS。TASK-007 完成 Windows、Linux sanitizer、真机与诊断开关性能回归。修正测前帧时间戳计入首秒的问题后，AC-001～006 PASS。2026-12-28 用户确认签收 v0.1.2，TASK-008 完成[归档](../../evidence/PROD-RUNTIME-RELIABILITY/2026-12-28-task008/manifest.json)，验收提交 `75d364801cd2`，未对外发布。下列历史证据仅适用于对应版本。

2026-12-27 [v0.1.1 TASK-008](../../specs/product/input-reliability/validation.md) S6 PASS，用户已明确签收。LI-001～004 全部关闭。[总清单](../../evidence/PROD-INPUT-RELIABILITY/2026-12-27-task008/manifest.json) 关联验证标签、六份历史清单和签收依据。

2026-12-27 [v0.1.1 TASK-007](../../specs/product/input-reliability/validation.md) AC-005/006 PASS。三轮真人和四轮注入分别核验，Windows、Linux sanitizer 各 7/7。60 Hz 采集开关均达标，120 Hz 经双指触摸实测，未持续锁定。

2026-12-27 [v0.1.1 TASK-006](../../specs/product/input-reliability/validation.md) AC-004 PASS，归档密集滑动轨迹的新策略重放接受 1175/1175，判定和分数不变。AC-005/006 全矩阵待执行。

2026-12-27 [v0.1.1 TASK-005](../../specs/product/input-reliability/validation.md) S4 契约与预期夹具审查 PASS，AC-004～006 未运行。

2026-12-27 [v0.1.1 TASK-004](../../specs/product/input-reliability/validation.md) 主机 5/5 PASS，签名包构建通过，5 轮真机原调度与 Replay 核验通过，S3 PASS。

后续 v0.1.1 已完成 TASK-001～008 的调查、工具及修复实现；AC-001～006 与工具验证 PASS，实现 Complete，验证 PASS，已签收 Accepted；独立状态见 [v0.1.1 验证记录](../../specs/product/input-reliability/validation.md)。下文所有历史 PASS 均不作为 v0.1.1 的验证结论。
