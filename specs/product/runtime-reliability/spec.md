---
id: PROD-RUNTIME-RELIABILITY
legacy_ids: []
title: HRK v0.1.2 运行时可靠性与异常恢复
domain: product
spec_status: Approved
approval: Approved
approver: 当前会话用户
approval_date: 2026-12-28
approval_evidence: 用户要求“继续完成v0.1.2 task002”，随后要求“继续完成v0.1.2 task003”、“继续完成v0.1.2 task004”、“继续完成v0.1.2 task005”、“继续完成v0.1.2 task006”和“继续完成v0.1.2 task007”，授权范围见 §1
implementation_status: Complete
validation_status: PASS
release_status: Accepted
canonical_spec: specs/product/runtime-reliability/spec.md
requirements_version: 4
---

# v0.1.2 运行时可靠性与异常恢复

## 1. 范围和决策

2026-12-27 用户先选择方案 A 编写文档，随后明确要求“完成v0.1.2 task001”，授权 S1 审查、定稿与静态验证。用户随后要求“继续完成v0.1.2 task002”。在 S2 主机对照后，用户明确要求“继续完成v0.1.2 task003”，授权定位恢复。用户继续要求“继续完成v0.1.2 task004”，授权 S3 时钟健康监测、EOF 分界及对应验证。用户随后明确要求“继续完成v0.1.2 task005”，授权 S3 的命令清理与生命周期分支及对应验证。2026-12-28 用户要求“继续完成v0.1.2 task006”，授权 S3 故障报告、轨迹兼容、状态展示及相应验证，不含 S4 设备验收或签收。随后用户要求“继续完成v0.1.2 task007”，授权 S4 主机、真机和性能验收，不含 S5 签收或发布。2026-12-28 用户要求“完成task008”，并明确回复“确认签收 v0.1.2，完成归档”。签收范围为本版运行时可靠性与异常恢复，未对外发布。基线为 [系统规格](../../../SPEC.md)、[v0.1.0](../rhythm-kernel/spec.md) 与 [v0.1.1](../input-reliability/spec.md)。仅拟改变下列异常路径和平台命令清理行为。四项风险的静态证据见[评审记录](validation.md)，动态复现属 S2。

玩家应能在正常播放中切换测量或刷新率，在定位失败、时钟停止或应用离开前台时得到明确结果，并能重新加载继续使用。排除校准、缩短 40 ms 余量、玩法与计分变化、自动续播、跨设备发布及大规模重构。

| 需求编号 | 场景与条款 | 优先级 | 验收 |
|---|---|---|---|
| PROD-RUNTIME-RELIABILITY-REQ-001 | 区分 seek 参数拒绝、后端失败和成功提交，见 §2 | P0 | AC-001 |
| PROD-RUNTIME-RELIABILITY-REQ-002 | 限制歌曲中途无进展的持续时间，见 §3 | P0 | AC-002 |
| PROD-RUNTIME-RELIABILITY-REQ-003 | 按命令语义保留或清理输入，见 §4 | P1 | AC-003 |
| PROD-RUNTIME-RELIABILITY-REQ-004 | 后台、Surface、音频中断及 EOF 的失败可观察，见 §4～5 | P1 | AC-004 |
| PROD-RUNTIME-RELIABILITY-REQ-005 | 可重复注入故障，保留旧轨迹、Replay 与实时性能，见 §5～6 | P0 | AC-005、AC-006 |

已确认的判定丢失、状态失配或无法停止升级为 P0。全部条款按本版本验收。

## 2. 状态与恢复

沿用 SessionState、Error、纳秒 TimeNs、同步控制返回值和现有命令入口。下表的“故障终止”指停止并释放音频、冻结最后可信歌曲位置、进入 Finished，保留最后已提交的水位、判定、分数与 Replay 前缀。清理范围见 §4。不得按目标位置截断、补记 MISS 或伪造正常结束。返回 BackendFailure，诊断见 §5。此时 pause/resume/seek 返回 InvalidState，stop 幂等，成功 load 后从 Ready 显式 start。

| 触发 | 结果 |
|---|---|
| 非 Ready/Playing/Paused 的 seek，或合法状态下 host 为负、目标不在闭区间 [0,D] | 分别返回 InvalidState、InvalidArgument，不调用音频变更操作（允许读取 D），不清理输入，不改变 epoch |
| 合法 seek 后端成功 | 按 v0.1.0 重建目标（含边界），保持调用前状态，更新锚点与水位，清理旧输入 |
| 合法 seek 后端失败，包括 Renderer 创建或重启失败 | 三个允许状态均故障终止，不假定旧音频仍可用 |
| 显式 pause 或系统要求暂停，Playing 下音频暂停失败 | 故障终止，禁止继续 Playing |
| start/resume 启动失败且后端保证未运行 | 返回 BackendFailure，保持 Ready/Paused，不重锚，不改变已提交结果。若无法保证未运行则故障终止 |

最后可信位置为操作前 SongClock 已缓存的值（update 取本帧 now），不在失败后查询位置。失败不递增 epoch。故障后的重复 stop 保持快照与首因。未运行保证必须来自后端明确的失败结果，且原资源可重试。IAudioBackend 增加只读 launchFailureRetrySafe()，仅在 start/resume 失败后读取，默认 false，已有实现无需新增覆盖即可编译，原方法签名不变。仅凭本地 running 标志不足以证明，Harmony 启动失败无此保证时走故障终止。内部 seek 重启失败归 seek。参数检查顺序为 Session 状态、host 和目标、后端变更。Harmony 桥接层类型及范围预检仍先于 Session。

## 3. 时钟健康

适用于 Harmony 音频驱动的 Play、Replay、AutoPlay 和明确启用同策略的注入后端。普通 Headless 和旧轨迹不启用。D 为音频时长。S1 固定无进展阈值 T = 500 000 000 ns。它是故障响应预算，独立于输入余量，非设备测量值。

1. 进入 Playing 或播放中成功 seek 时，以该次操作完成时的单调 host 时间和歌曲位置建立基准。健康 host 取 CLOCK_MONOTONIC，独立于输入 anchor 的调用参数。每次 Playing update 按原顺序读 now 和 clockSample，随后取一次健康检查时刻。若本次歌曲位置严格高于上次基准，先刷新基准再判断超时。暂停、停止、重新加载或终止解除监测，恢复后重新计时。
2. 当 now < D 且位置未推进，若 host 差值小于 T，沿用既有采样回退和输入规则。连续失败与采样成功但位置不变都不得刷新基准。差值达到或超过 T 的首次 update 在消费本帧输入前故障终止。没有 update 时不承诺墙钟响应。长帧后位置已推进不误报，status/render 不单独计时或触发终止。
3. now ≥ D 时优先执行原模式 EOF 规则。Harmony Play 仍按 v0.1.1 §4.9 的采样条件及第八次 update 兜底。超时保留到 D 的提交并报告 BackendFailure。正常结束或超时结束时若音频暂停失败，释放音频并报告 BackendFailure，保留本帧已提交结果。ReplayFull 在提交中断时优先，按 §5 处理。

## 4. 控制与输入边界

| 操作 | 平台队列、Session 队列、重排暂存及活跃触点 |
|---|---|
| measure、120hz、未知命令、参数或状态拒绝、未触发终止的控制失败 | 均保留，命令本身的返回结果沿用旧约定 |
| 成功 pause、seek、stop、替换加载、故障终止 | 清空旧输入与活跃集，不合成释放、不提前提交。清理仅覆盖该边界已发布的项，随后到达的旧事件按 epoch 或非播放规则处理 |
| start/resume 成功 | 沿用原平台旧队列清理和新 epoch 规则 |
| 后台、Surface 销毁、音频中断 | Playing 时走暂停路径并传递结果。非 Playing 时不重复暂停，清理平台残留。Surface 资源无论暂停结果均须释放，回前台或重建不自动恢复 |
| 正常 EOF 或 EOF 采样超时 | 保留各模式既有收尾和平台 pending 对账。暂停失败时按故障终止清理 |

foreground 沿用既有命令返回并保留输入。音频 interrupt 或 error 信号在帧控制区 poll 前走后台路径，同帧合并一次，error 优先标识来源。已处理信号不得触发重复暂停。

本节替换 v0.1.1 §4 对测量、刷新率和未知命令执行后清空平台队列的规定，仅对新策略生效。清理逐项沿用 lifecycle_clear，非播放轮询沿用 inactive_drain。每项至多一个终态，已接受项不重复结账。

## 5. 错误与兼容

同步命令、update 和关联诊断报告实际结果，后台命令不得无条件成功。无返回通道的回调通过下一次 status 可见。为 status 增加只读字段 faultCause（字符串，none、seek、clock_stall、pause、eof_timeout、eof_pause、start、resume）与 pauseFailed（布尔值）。初值 none/false，首次故障终止或 EOF 超时锁存首因及是否伴随暂停失败，成功 load 才清除。原 error 保留最近操作语义。后台或 Surface 暂停失败的来源由对应 control 标识。

| 同一操作的条件（依次匹配） | 返回 / 结束状态 | 新锁存 faultCause / pauseFailed |
|---|---|---|
| ReplayFull，含第八次等待 EOF 的提交中断 | ReplayFull，不推进至 D，按 v0.1.1 §4.9 保留提交前缀。暂停成功 Paused，失败故障终止 | 成功不锁存，失败 pause / true |
| EOF 等待超时且已提交到 D | BackendFailure / Finished | eof_timeout / 本次暂停是否失败 |
| 正常 EOF 已提交但暂停失败 | BackendFailure / Finished | eof_pause / true |
| 显式或生命周期暂停失败 | BackendFailure / Finished | pause / true |
| 其他故障终止 | BackendFailure / Finished | seek、clock_stall、start 或 resume / false |

正常 EOF 暂停成功保留原 update 结果。EOF 收尾失败优先于普通输入拒绝，拒绝仍逐项记录。后台、Surface 和音频信号的嵌套暂停结果传至外层 control 和 error，非 Playing 无需暂停时返回 Ok。未触发锁存的操作不改已有锁存，含失败 load。故障后的 Replay 仅证明已接受输入，核对结果须停在对应提交边界，不把它独立播至 D 的新增判定计入故障快照。

### 5.1 轨迹与离线重现

Replay 文件和规则版本不变。继承 [v0.1.1 §4.1～4.10](../input-reliability/spec.md) 的 JSONL、整数编码、精确键、调度、错误和 CLI，仅作以下增量。

| traceVersion / captureConfig.policy | 读取与执行 |
|---|---|
| 1 / v0.1.0-observe | 按旧校验和即时路径执行，沿用原查询与清理 |
| 1 / v0.1.1-reorder | 按原 40 ms 重排、EOF 和命令清理执行 |
| 1 / v0.1.2-runtime | provenance.policyVersion 必须同名，按本规格执行，Play 保留原重排，Replay/AutoPlay 无输入等待 |
| 其他组合或新旧策略标识混用 | TraceUnsupportedVersion，禁止降级或补造记录 |

旧策略禁止以下扩展。新策略 captureConfig 增加 stallTimeoutNs（i64，等于 T），inputDeliveryGrace 记录后端的 40 ms。control.operation 增加 audio_interrupt、audio_error。每个顶层 load 的 begin 增加 mode（Play/Replay/AutoPlay）及 replaySha256（仅 Replay 为原文件小写 SHA-256，其他为 null）。同一采集重载使用相同资产及模式。新策略采集须在首次 load 前开始，缺失所需资产信息标记不完整。Replay 模式 replay/minimize 额外要求 --replay 指向原文件，缺失或哈希不符报 TraceAssetMismatch，AutoPlay 由原规则生成。

新增 kind=runtime，含共同键、运行记录键（source=session）、actionSequence（u64）及下表对应行精确键。按 sourceSequence 嵌入所属 action 起止之间，嵌套控制归最近未闭合操作。使用独立记录，不占 clock.queryIndex。

| phase（字符串） | 附加键与出现条件 |
|---|---|
| backend | 每次实际音频 load/start/resume/seek/pause/stop 返回后各一条。method（上述字符串）、result（Error 名，void stop 记 Ok）、failureStage（成功 null，失败为 create/restart/start/resume/pause/other，按失败点）、retrySafe（bool，仅 start/resume 失败并满足 §2 保证时 true）。seek 内部创建和重启只记在 seek 结果中。IAudioBackend 新增默认返回 Other 的只读 failureStage()，在失败后读取，现有后端可不覆盖，所有模块须一起重编译 |
| platform | 每次 request_120hz、surface_create 或 surface_resize 的平台操作结束后记录一次 result（Error 名，含缺少组件时的命令结果），与音频结果分开 |
| baseline | 每次进入 Playing 或 Playing 成功 seek 后一条。hostTime、songNow（i64，§3 初始基准） |
| check | 每次 Playing update 一条，包括 EOF。hostTime、songNow、baseHostTime、baseSongTime（i64，后两项为检查前基准），decision（eof/progress/stall/wait，依次判断到 D、严格推进、达到 T、其余） |
| outcome | 每个最外层 control/update 的 end 紧前一条。state（Created/Loading/Ready/Playing/Paused/Finished）、songNow（i64，缓存值）、faultCause、pauseFailed（§5 类型和值），含无变化的结果 |

离线按原顺序注入 backend 返回、健康 host、原 clock 查询及外部平台调用结果。基准歌曲位置、决策、清理、锁存和控制结果由执行推导，逐项比对，不能用记录的终态驱动清理。新 result.json 的 boundaries 每项增加 state、songNow、faultCause、pauseFailed（同 outcome，嵌套 end 取当时值）。旧输出不变。

缺键或多键报 TraceInvalidSchema，非法枚举或值越界报 TraceInvalidValue，断链报 TraceMissingReference，缺基准、检查或结果报 TraceIncomplete，调用缺失、多余或乱序报 TraceQueryMismatch，调度不可判定报 TraceScheduleAmbiguous。不能完整重现时按原 CLI 失败退出。仍按 §4.6 各来源 65536 槽、每槽 ≤256 B、总计 ≤33 MiB 分配，runtime 每条用一个 Session 槽。满时计丢失且 complete=false，不覆盖、不扩容、不改变判定。

保持 C++17、平台隔离、既有队列容量和实时路径约束，不新增第三方依赖。注入仅限测试构建。性能沿用 [v0.1.1 测试计划](../input-reliability/test-plan.md) 的同场景基线与门限。证据不含凭据、签名材料及私人设备标识。

## 6. 验收标准

| 编号 | 客观通过条件 |
|---|---|
| PROD-RUNTIME-RELIABILITY-AC-001 | §2 各允许状态及非法边界符合表格。失败前后已提交结果逐项一致，无孤立运行音频，重新加载可播放 |
| PROD-RUNTIME-RELIABILITY-AC-002 | §3 阈值两侧、恰好到达、短暂恢复、长帧、暂停与 EOF 交界均符合预期，无额外提交或无限等待 |
| PROD-RUNTIME-RELIABILITY-AC-003 | §4 保留类命令与无命令对照的输入次序、判定和分数相同。清理类操作无重复终态、残留触点或跨 epoch 提交 |
| PROD-RUNTIME-RELIABILITY-AC-004 | 生命周期及 EOF 成功、单故障、叠加故障的状态、错误优先级、锁存与恢复符合 §2～5，无静默成功 |
| PROD-RUNTIME-RELIABILITY-AC-005 | 每类故障可按固定调度重复得到相同决策和结果，旧轨迹与旧 Replay 结果无差异，新策略严格解析并可重现 |
| PROD-RUNTIME-RELIABILITY-AC-006 | 核心、架构、实时路径、性能和真机生命周期回归满足基线，无未解决 P0。合成故障与设备实际经历分别归档 |

## 7. 推进门禁

S1～S5 是顺序执行的 Workflow Step。S1 定稿与 S2～S3 实施属于产生交付物的 Action Step。每步的 Validation Gate 以对应任务的完成依据为准，S1 另须有本次评审授权，S2 开始前须取得实施授权。S5 是仅保存证据的 Recording Step，不替代 S4 验收。

S1（TASK-001，评审）核对四项风险与反例，冻结阈值、失败策略和轨迹契约，记录审批证据。S2（TASK-002，实施）建立注入与旧行为对照。S3（TASK-003～006，实施）逐项修复并验证。S4（TASK-007，验证）汇总全部 AC，缺必要环境记 BLOCKED。S5（TASK-008，记录）在验收通过且用户签收后归档。S1～S5 已完成，签收版本为 `75d364801cd26ca685a19d30afe0f484cfec9d91`，详见[任务](tasks.md)、[测试计划](test-plan.md)和[验证记录](validation.md)。
