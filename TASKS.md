# HRK 任务索引

## v0.3.0 Slide、Flick、Trace 与多指换手（S5）

2026-12-30 用户要求分阶段迭代。[规格](specs/product/gesture-reference/spec.md)和[设计](specs/product/gesture-reference/design.md)已获 S1 批准。[TASK-001～008](specs/product/gesture-reference/tasks.md)中 TASK-001～006 已通过 S1～S3 阶段检查，TASK-007 的 AC-006 未通过，TASK-008 已完成[带阻塞项的 S5 阶段签收与归档](docs/acceptance/v0.3.0.md)。关联[测试计划](specs/product/gesture-reference/test-plan.md)及[验证记录](specs/product/gesture-reference/validation.md)。

## v0.2.0 连续触摸、Arc 轨迹判定与 3D 玩法场景（S5 已签收）

2026-12-29 S1 已批准。[规格](specs/product/arc-reference/spec.md)与[设计](specs/product/arc-reference/design.md)见功能目录。[TASK-001～008](specs/product/arc-reference/tasks.md)中 TASK-001～008 已完成，S4 验收 PASS，2026-12-30 S5 已签收归档，关联[测试计划](specs/product/arc-reference/test-plan.md)和[验证记录](specs/product/arc-reference/validation.md)。前版反馈可读性复测单独跟踪。

## v0.1.4fix Mania 真人可玩性与判定反馈（S5 已带阻塞项签收）

2026-12-29 用户确定选题与版本号，后续授权实施至 S4。[规格](specs/product/mania-feedback/spec.md)与[设计](specs/product/mania-feedback/design.md)已评审。[TASK-001～008](specs/product/mania-feedback/tasks.md)中 001～006 已实施，007 待复测反馈可读性，008 已归档阶段材料，产品验收待 AC-006 通过。见[两局调查底稿](specs/product/mania-feedback/investigation.md)、[测试计划](specs/product/mania-feedback/test-plan.md)与[验证记录](specs/product/mania-feedback/validation.md)。

## v0.1.4 Mania 多轨参考规则与长按（S5 已完成，已签收）

2026-12-28 S1 已批准。[规格](specs/product/mania-reference/spec.md)与[设计](specs/product/mania-reference/design.md)对应的[任务计划](specs/product/mania-reference/tasks.md)已完成 TASK-001～008，2026-12-29 用户签收，已归档，未发布。关联[测试计划](specs/product/mania-reference/test-plan.md)和[验证记录](specs/product/mania-reference/validation.md)。

## v0.1.3 时钟精度、校准与低延迟反馈（S5 已完成，已签收）

2026-12-28 用户授权分阶段推进。[规格](specs/product/timing-calibration/spec.md)及[设计](specs/product/timing-calibration/design.md)已评审。[TASK-001～008](specs/product/timing-calibration/tasks.md)已完成评审、实现与主机、真机验证，用户已签收，TASK-008 已归档，未发布。关联[测试计划](specs/product/timing-calibration/test-plan.md)及[验证记录](specs/product/timing-calibration/validation.md)。

## v0.1.2 运行时可靠性与异常恢复（S5 已完成，已签收）

2026-12-27 按用户授权完成 TASK-001 风险审查与契约定稿。[规格](specs/product/runtime-reliability/spec.md)与[设计](specs/product/runtime-reliability/design.md)已评审。[任务计划](specs/product/runtime-reliability/tasks.md)中 TASK-002 故障注入与旧行为对照已完成，TASK-003 定位恢复已完成，TASK-004 时钟健康监测与 EOF 分界已完成，TASK-005 命令清理与生命周期错误传递已完成，2026-12-28 TASK-006 故障报告与轨迹兼容已完成，TASK-007 主机与真机验收通过，用户确认签收，TASK-008 完成归档，未发布。关联[测试计划](specs/product/runtime-reliability/test-plan.md)和[验证记录](specs/product/runtime-reliability/validation.md)。

## 文档迁移（历史）

用户于 2026-09-19 明确要求：“按照harmony-agent-template下的模板重构HRK项目文档，移除HRK下现有代码”。授权范围为文档迁移和旧代码清理。

| 工作 | 验收依据 | 状态 |
|---|---|---|
| 保存原始需求和历史证据 | 迁移记录的快照哈希 | DONE |
| 建立系统文档、五件套和索引 | 模板结构与链接检查 | DONE |
| 移除旧代码、CI、构建配置与产物 | 迁移清单中路径不存在 | DONE |
| 检查并记录结果 | VALIDATION 实际命令 | DONE |

## v0.1.0 产品实现

2026-09-19 用户授权“完成v0.1.0迭代”。规格已审查并明确序列化、规则、输入、seek 和测量契约；实现及验证按 [功能任务](specs/product/rhythm-kernel/tasks.md) 执行。

本轮七项功能任务均 DONE；验收结果和剩余环境限制见 [验证记录](VALIDATION.md)。

## v0.1.1 LateInput 整改（已签收）

v0.1.1 配套文档已建立：[规格](specs/product/input-reliability/spec.md)、[设计](specs/product/input-reliability/design.md)、[任务](specs/product/input-reliability/tasks.md)、[测试计划](specs/product/input-reliability/test-plan.md)、[验证记录](specs/product/input-reliability/validation.md)、[根因调查报告](specs/product/input-reliability/root-cause.md)。2026-09-21 用户先后授权完成 TASK-001～003 并提交已完成工作；调查契约、全链路采集、原始调度/最小化工具与对应主机验证完成，LI-002 采集能力关闭，2026-12-27 TASK-004 通过 AC-002/003，LI-001/003 关闭。用户要求完成 TASK-005，S4 规格与设计评审通过。用户继续授权 TASK-006，输入修复通过 AC-004。用户授权 TASK-007，主机与真机回归通过 AC-005/006。2026-12-27 用户确认签收，TASK-008 完成证据归档，LI-001～004 全部关闭。

用户本轮明确要求登记；不计入 v0.1.0 新增功能实现。

| 工作项 | 调查与完成条件 | 状态 |
|---|---|---|
| LI-001 原因定位 | 区分平台分发延迟、事件乱序、重复事件、音频/输入时钟映射及水位推进；保留可复现输入与时间线，给出有证据的根因 | DONE |
| LI-002 事件类型 | 对被拒绝的 DOWN/MOVE/UP/CANCEL 分别计数，记录 pointer、原始时间、映射时间、接收时间和拒绝原因；采集方式不得破坏实时路径约束 | DONE（AC-001；设备性能回归另属 AC-006） |
| LI-003 判定影响 | 对比接收前原始输入、接受输入和判定结果，确认是否改变 PERFECT/MISS、分数或 pointer 生命周期；不能仅凭已接受 Replay 一致认定无影响 | DONE |
| LI-004 修复及回归 | 先完成规格与设计评审，再实施修复；覆盖双指、密集 MOVE、暂停恢复、EOF 和不同刷新率；重跑真机与 Headless 并记录残余拒绝的边界 | DONE |

基线：两轮真人测试 LateInput=17/3、overflow=0，用户感知正常、已记录 Replay 与 Headless 一致。历史两轮未采集拒绝明细，后续真人样本结论见[调查报告](specs/product/input-reliability/root-cause.md)；如调查确认核心正确性缺陷，应升级为 P0 并按门禁处理。详见 [验证记录](VALIDATION.md)。
