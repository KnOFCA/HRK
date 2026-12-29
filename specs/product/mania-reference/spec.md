---
id: PROD-MANIA
legacy_ids: []
title: HRK v0.1.4 Mania 多轨参考规则与长按
domain: product
spec_status: Approved
approval: Approved
approver: 当前会话用户
approval_date: 2026-12-28
approval_evidence: 用户明确回复“批准 S1 规格，进入 S2，完成后等待”，随后要求“进入 S3，完成后等待”和“继续完成S3”，此后要求“进入 S4，完成后等待”。2026-12-29 用户回复“批准 S4 验收，进入 S5 签收归档，完成后等待”，未授权发布
implementation_status: Complete
validation_status: PASS
release_status: Accepted
canonical_spec: specs/product/mania-reference/spec.md
requirements_version: 2
---

# v0.1.4 Mania 多轨参考规则与长按

## 1. 范围与授权

2026-12-28 初稿仅限文档。用户随后要求“按项目驱动分阶段完成v0.1.4迭代，每阶段后等待”。以下为已批准的 S1 规格，授权证据见元数据。以[系统规格](../../../SPEC.md)、[内核与 ReferenceGame](../rhythm-kernel/spec.md)、[输入可靠性](../input-reliability/spec.md)、[运行时恢复](../runtime-reliability/spec.md)和[时间校准](../timing-calibration/spec.md)为基线。

目标是用第二个独立 Game Module 验证同一内核能否承载多轨同时输入和跨帧持有状态。玩家局前选模块，在 Harmony 操作 Tap 与 Hold，开发者在 Headless 重建同一局。首版采用自定义小型谱面和二级判定，不引入第三方谱面兼容、滑键换轨、持续加分、连击、变速、编辑器或 3D 场景。

| 需求编号 | 内容 | 优先级 | 验收 |
|---|---|---|---|
| PROD-MANIA-REQ-001 | 独立模块选择、谱面校验及稳定对象身份 | P0 | AC-001 |
| PROD-MANIA-REQ-002 | 多轨 Tap、和弦、边界与确定性计分 | P0 | AC-002 |
| PROD-MANIA-REQ-003 | Hold 起止、触点归属、释放、取消与超时 | P0 | AC-003 |
| PROD-MANIA-REQ-004 | 校准、生命周期、seek 和中断重建 | P0 | AC-004 |
| PROD-MANIA-REQ-005 | AutoPlay、Replay、轨迹兼容及跨端一致性 | P0 | AC-005 |
| PROD-MANIA-REQ-006 | 可操作的 Harmony 场景、双模块回归与架构评估 | P1 | AC-006 |

## 2. 模块与谱面契约

- 默认 ReferenceGame 维持 gameId=1、ruleVersion=1 和原入口。新增显式选择 mania，gameId=2、ruleVersion=1。Headless 与 Harmony 使用同一实现。局前切换，仅允许无活动局且试校、采集已退出。已加载、播放或暂停时切换返回 InvalidState。未知模块返回 InvalidArgument，不静默回退。录制前固定模块，失败不沿用旧局对象。
- 采用无 BOM 的 UTF-8 JSON，整数只接受 JSON 整数字面量（无小数或指数），键按解码后比较，顶层仅 format、lanes、notes 三个必填字段。format 固定字符串 hrk-mania-1，lanes 为 4～8 的整数，notes 为 1～100000 项数组。时间采用相对 PCM 起点的整数毫秒，转换为有符号 64 位纳秒后计算。Tap 只含 type=tap、lane、startMs，Hold 只含 type=hold、lane、startMs、endMs。lane 为从 0 起的整数且小于 lanes。时间非负且不超过内核 maxTime，Hold 时长至少 200 ms。重复键、未知字段、缺项、越界、错误类型或非法编码均报 ChartParseError。
- 数组可无序，按原数组序号加一赋 EntityId，按 (startTime,lane,EntityId) 编译。每轨相邻对象的下一起点减去上一终点须严格大于 100 ms，Tap 终点等于起点。允许跨轨同时开始或结束。对最后终点加 50 ms 再加 1 ns 得到谱面结束时间，超出内核上限拒绝谱面。PCM 不足按既有加载契约拒绝。chartHash 沿用原始字节哈希。
- 示例以四轨为例，轨 0 的 Tap 与轨 2 的 Hold 在 1000 ms 同时开始，Hold 在 2000 ms 结束。两者均命中时共计 200 分。示范音频须附节拍和对象对应表，标出预备拍、空拍和尾音，避免把无音符节拍误认成校准误差。

## 3. 判定、归属与计分

输入仅取 Session 正式提交的 InputEvent。以归一化横坐标 x 映射到 min(lanes−1, floor(x×lanes))，x=1 属最后一轨，内部边界属右轨。按存储的坐标值提升到双精度后计算，y 不参与判定。坐标合法性沿用内核。判定窗 J=50 ms，起止均含两端。

1. 使用歌曲纳秒时间。每个输入前按该输入时间推进超时，再处理本事件。同刻输入按已接受 FIFO 顺序执行。每帧处理完可提交事件再推进到已提交水位。到期时刻为相应目标加 J 加 1 ns，按 (到期时刻,lane,EntityId) 输出。过窗后才到达的输入不得复活对象。
2. DOWN 只检查该轨唯一落在起点窗内的待判对象，一次至多消耗一个。空击不计分。Tap 立即 PERFECT。Hold 从待判转为持有，绑定 pointerId 与原轨，头部暂不计分。未按中起点的 Tap 或 Hold 在起点超时后一次 MISS。
3. 每个 pointerId 同时最多持有一个 Hold，每轨至多一个持有者。已持有的 ID 再次 DOWN 忽略，另一 ID 不得抢占。MOVE、跨轨移动及其他 ID 的 UP/CANCEL 均不改变归属。仅持有者 UP 在尾窗内为 PERFECT，早放为 MISS。持有者 CANCEL 立即 MISS，即使位于尾窗内。无释放时尾部超时 MISS。终态释放归属，后续同 ID 可重新按下。没有所有权的释放忽略。
4. 拒绝或清理的输入不触发规则。若旧释放被拒绝，原持有关系保留至正式释放、超时或 §4 中断，不能用新 DOWN 暗中转移。此为缺少独立接触世代标识时的首版限制，须专项验证。
5. 每个对象仅输出一次 JudgmentResult，PERFECT=1、MISS=2，分别加 100、0 分，perfect 和 miss 各计对应对象数。Tap 和未起按 Hold 的 targetTime 为起点，已持有 Hold 为终点。inputTime 为终态触发事件、到期或中断的时间，error=inputTime−targetTime。正常结束时 perfect+miss 等于对象总数。故障或手动停止仅保留已提交结果。

## 4. 时序与生命周期

Harmony Play 的 DOWN、MOVE、UP、CANCEL 同样使用 [v0.1.3 §4](../timing-calibration/spec.md) 的触摸补偿、重排及水位。因越界、迟到、满队列被拒的释放不补发。画面偏移及中性触摸提示不改变持有、计分或 Replay。Replay、AutoPlay 不再次补偿。

| 场景 | 行为 |
|---|---|
| Play 成功暂停，含后台、Surface 销毁或音频中断实际暂停 | 先按已有契约清理未提交输入，在冻结水位 W 按轨号结束全部持有为 MISS，清空归属。恢复后不自动接续。无持有时不增加中断记录 |
| Play 成功 seek 到 q | 保留已提交时间 ≤ q 的输入与中断，截断其余，从头重建并推进到 q。重建后仍持有的对象按 q 中断。跳过未起按的对象按起点超时规则处理。新分支不得继承旧触点 |
| Replay / AutoPlay 暂停和 seek | 暂停冻结逻辑持有。seek 重建至目标含同刻记录，保留重建的逻辑持有供后续录制事件释放。清理平台触点，不改写录制 |
| 失败、stop、重新加载 | 参数拒绝不改局面。故障终止和 stop 释放归属，不强制结算未来对象，沿用 v0.1.2 错误与重载策略 |
| EOF | 按原顺序先处理结束快照，再推进至 D，未释放持有按尾部到期结算，不合成 UP。保留超时或暂停失败的故障报告 |

## 5. 可重现性与显示

- AutoPlay 在轨道中心生成 Tap 的 DOWN、UP（同刻按此顺序）及 Hold 的起点 DOWN、终点 UP。pointerId=lane+1，y=0.5。同刻按轨号，再按对象内顺序排列。完整运行应全 PERFECT。
- 原 Replay v1 无控制记录。仅为 Mania 使用格式 v2，保留头部身份校验，按总顺序记录已接受输入与持有中断。中断只表示在指定歌曲时间推进超时后结束现有持有，不模拟原暂停时长或物理触摸。同刻先前输入、中断、恢复后的输入按录制次序重放。无持有时出现中断、时间倒退、截断或非法记录拒绝。跨模块和规则不匹配沿用 ReplayIncompatible，谱面不符沿用 ReplayChartMismatch。旧 ReferenceGame 文件保持原格式与行为。
- GameDescriptor 增加默认值 1 的 uint32_t replayVersion，Mania 指定 2。IGameRules 增加默认返回 false 的 bool hasContinuousState() const 和默认空操作 void interrupt(TimeNs, IJudgmentSink&)。前者查询是否有持有，后者仅在推进后查询为真时调用，按 §4 一次清空。原实现源码兼容，随工程重编译。内核只按能力分派。
- Harmony 显示等宽轨道、判定线、可区分的 Tap、Hold 头体尾与模块名。按显示时钟定位，起点或终点到达对应显示时间时与判定线对齐。尺寸变化时绘制和触摸使用相同区域。局前展示轨数及节拍说明，结束展示分数和计数。禁止在内核加入按 Mania 身份选择玩法的分支。

### 5.1 Replay v2

小端，无填充。前 28 字节沿用 [v1](../rhythm-kernel/spec.md) 的 HRKR、formatVersion、kernelVersion、gameId、chartHash、ruleVersion，版本分别为 2、1，模块与规则见 §2。偏移 28 为 u32 总记录数 N，随后 N 条各 28 字节。每条依次为 u32 kind、i64 songTime（ns）、u32 pointerId、u32 phase、f32 x、f32 y。kind=0 的后 24 字节完全沿用 v1 输入编码和合法性。kind=1 是中断，时间之后 16 字节必须全零。文件顺序即总顺序，时间非递减且在 [0,D]，D 为 PCM 时长。空记录合法。

按以下顺序拒绝，加载前完成校验，不改写原录制。

1. 不足 32 字节或 magic 错为 ReplayInvalid。未知格式或内核版本为 UnsupportedVersion。
2. 按格式验证精确长度、计数、字段、时间域 [0,maxTime] 和顺序，错误为 ReplayInvalid。v2 输入 ≤1000000，中断 ≤100000，文件精确为 32+28N 字节，最大 30800032 字节。先校验大小再分配。v1 保留原路径。
3. 绑定模块时格式能力、gameId 或 ruleVersion 不符为 ReplayIncompatible，再查哈希，不符为 ReplayChartMismatch。超过 D、中断多于谱面 Hold 数、按序模拟至中断时无持有均为 ReplayInvalid。模拟使用独立重置状态，不对外提交结果。

### 5.2 容量、故障与证据

- Play 在加载时独立预留全部输入及每个 Hold 至少一个中断槽，失败返回 BackendFailure，不进入可播放状态。seek 仅在后端成功后截断并回收槽位，原地重置重建，无热路径分配。后端失败沿用 v0.1.2，禁止提交新分支。每条中断至少结束一个不同的 Hold。若预留不变量失效，禁止追加或结算该中断，故障终止并要求重载，报告 BackendFailure。
- 第 1000001 个原可提交输入拒绝，ReplayFull 优先于本帧其他拒绝及 EOF 等待失败。止于本帧最后已提交时间（无则原 W），不推至帧末，走 §4 暂停。成功时用独立槽记录必要中断，失败则无中断，保留暂停故障并要求重载，update 仍返回 ReplayFull。恢复不释放录制容量，回退截断可释放。
- 正常结束比较最终保留分支至 D 的全部有序判定字段、分数和计数。停止、故障或中途快照另存已提交水位和保留记录数，仅重建该条数并推进到该水位，比对相同字段，不补未来超时。文件自身不证明完局。控制、清理、故障与物理触点仅对照原调度。
- Mania 的 traceVersion=1，captureConfig.policy 和 provenance.policyVersion 使用 v0.1.4-mania。继承 [v0.1.3 诊断策略](../timing-calibration/spec.md) 的配置、容量和错误映射。captureConfig 增加 mania 对象，含 gameId、ruleVersion、replayVersion（u32）与 chartHash（u64 十进制字符串），须与加载身份一致。中断由成功控制及当时规则状态推导，按每次操作完成后的 Replay 记录序号与时间比对，seek 同步回退。沿用已有操作顺序和嵌套暂停，只处理一次。旧四策略禁止新增键。

### 5.3 绘制边界

使用完整触摸区域的归一化坐标。轨中心 (lane+0.5)/lanes，判定线 y=0.8，对象端点 y=0.8−0.4×(目标秒−显示秒)。绘制中心时间在 [显示时间−0.5 s, 显示时间+2 s] 的 Tap 和端点，Hold 体与该区间求交裁剪，包含跨越全屏的长条。采用静态几何，不以命中或持有改变可见性。绘制全部可见对象，不按数组顺序截断。提示叠加沿用 v0.1.3。

## 6. 验收标准

| 编号 | 客观通过条件 |
|---|---|
| PROD-MANIA-AC-001 | §2 合法谱面在两端产生相同 ID、时间、轨道与哈希。非法输入按约定拒绝，默认模块不变 |
| PROD-MANIA-AC-002 | 轨界、起点窗、和弦与同刻 FIFO 的完整判定顺序、误差和分数符合 §3 |
| PROD-MANIA-AC-003 | 多指、跨轨、提前释放、取消、超时与 ID 复用符合 §3，无抢占、重复结算或终局残留 |
| PROD-MANIA-AC-004 | 各 phase 校准一次。暂停、seek、故障、EOF 后的持有与结果符合 §4，原调度与录制重建在约定边界一致 |
| PROD-MANIA-AC-005 | AutoPlay 全命中。完整 Mania Replay 在两端及 Headless 四档调度下结果一致，损坏和身份冲突被拒，旧文件和原调度结果无回归 |
| PROD-MANIA-AC-006 | 真机可操作双轨同时长按、单独释放和混合 Tap。显示与触摸区域一致。两模块通过既有架构、实时路径与性能门限，交付内核和接口改动清单 |

## 7. 阶段与审批

S1 评审模块接口、谱面、规则、录制和错误矩阵，冻结数据格式及预期，登记实际批准。S2 建立模块和主机规则对照。S3 集成生命周期、录制、工具及 Harmony。S4 执行双端验收。S5 经明确签收后归档。每阶段后等待用户指令。

沿用[规格指南](../../README.md) §9。S1～S5 各为一个顺序阶段（Workflow Step）。评审、实现和验证等产出工作为 Action Step。阶段门禁（Validation Gate）依次为规格审查并获批准、主机规则对照通过、双端集成及重建对照通过、全部验收通过、明确签收并完成归档。证据登记（Recording Step）仅记录实际结果，不代替门禁。
