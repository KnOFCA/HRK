# HRK v0.1.1 任务计划

依据 [spec](spec.md) 和 [design](design.md)。整体 Implementation=Complete，Release=Accepted。2026-09-21 用户先后授权完成 TASK-001～003。调查契约已定稿，全链路采集已通过 AC-001。TASK-003 已完成原始调度回放、最小复现与对照工具，TEST-003 和 TEST-002 外部解析部分均已通过，详见[验证记录](validation.md)。2026-12-27 TASK-004 完成，AC-002/003 PASS。用户授权完成 TASK-005，S4 评审通过。用户要求继续完成 TASK-006，AC-004 PASS。用户要求继续完成 TASK-007，AC-005/006 PASS。2026-12-27 用户明确签收，TASK-008 完成归档，LI-004 关闭。

## 1. 任务清单

TASK-001～008 路径均为实际修改范围。测试编号定义于 [test-plan](test-plan.md)。

| 任务编号 | 来源 | 规格 | 受影响文件/交付物 | 工作与完成条件 | 依赖 | 对应测试 | 状态 |
|---|---|---|---|---|---|---|---|
| PROD-INPUT-RELIABILITY-TASK-001 | LI-001/002 | §3 S1、REQ-001 | 本功能五件套、系统导航及文档检查证据 | 定稿采集schema、容量、内存预算、注入接口，记录审查与真实实现授权 | 无 | TEST-009；TEST-001/002/003 仅检查设计覆盖，运行留给后续任务 | DONE |
| PROD-INPUT-RELIABILITY-TASK-002 | LI-002 | REQ-001 | `src/platform/harmony/backend.*`、`entry.cpp`、`src/app/composition.*`、`src/kernel/diagnostics/`、`src/kernel/gameplay/session.*` | 实现全链路采集及按phase/reason计数，满足AC-001 | TASK-001 | TEST-001/002（采集范围） | DONE |
| PROD-INPUT-RELIABILITY-TASK-003 | LI-001 | REQ-002 | `src/platform/headless/recorded_audio.*`、`tools/input-trace/`、`tests/input_trace_tests.cpp`、`tests/check-trace-cli.mjs` | 实现按原调度注入、时钟查询回放、最小复现和对照；验证见 validation TASK-003 | TASK-002 | TEST-003、TEST-002 外部解析范围 | DONE |
| PROD-INPUT-RELIABILITY-TASK-004 | LI-001/003 | REQ-002/003 | `root-cause.md`、tests、设备采集脚本、evidence | 采集真机事件，形成分类、因果链及判定/pointer差异，满足AC-002/003；未复现不标DONE | TASK-003 | TEST-003/004/007 | DONE |
| PROD-INPUT-RELIABILITY-TASK-005 | LI-004 | REQ-004、§3 S4 | 本功能五件套、design §9 ADR 和系统索引 | 根据证据冻结修复契约、兼容差异与预期夹具，关闭§8相关未决项，记录授权 | TASK-004 | TEST-005 预期审查 | DONE |
| PROD-INPUT-RELIABILITY-TASK-006 | LI-004 | REQ-004 | design §10 所列 Session、诊断、后端、工具与测试 | 最小修复确认缺陷，AC-004通过；不做无关重构 | TASK-005 | TEST-005、TEST-006 主机对照 | DONE |
| PROD-INPUT-RELIABILITY-TASK-007 | LI-004 | REQ-005 | `tests/replay_matrix.cpp`、CMake、`tests/DEVICE.md`、设备工具与验证证据 | 执行主机、真机、生命周期、帧率及性能回归，AC-005/006通过 | TASK-006 | TEST-006/007/008 | DONE |
| PROD-INPUT-RELIABILITY-TASK-008 | LI-001～004 | §3 S6、§7 | `validation.md`、TASK-008 manifest、TASKS/VALIDATION/CHANGELOG | 归档完整证据和稳定版本引用，逐条关闭AC及LI；真实签收后更新发布维度 | TASK-007 | 全部 | DONE |

## 2. 依赖与关闭规则

TASK-001 → 002 → 003 → 004 → 005 → 006 → 007 → 008。调查期间可完善文档，但不能越过S4实施未定义的行为修复。

LI-001由AC-002关闭；LI-002由AC-001关闭；LI-003由AC-003关闭；LI-004由AC-004～006及归档关闭。文档完成不关闭任何LI工作项。

## 3. 风险与范围

真机不可用、未捕获原因、轨迹丢失、诊断扰动、版本行为冲突均需保留真实状态；处理要求引用spec §3/5/8。签名问题已解决，详见验证记录。

不包含校准、Hold或其他路线功能；TASK-001 不创建产品源代码、测试代码或输入夹具。文档治理证据单独归档，不作为 AC-001～006 的运行结果。TASK-002/003 的具体文件分解见 design §6。
