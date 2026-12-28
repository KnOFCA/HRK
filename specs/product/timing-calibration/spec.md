---
id: PROD-TIMING-CALIBRATION
legacy_ids: []
title: HRK v0.1.3 时钟精度、校准与低延迟反馈
domain: product
spec_status: Approved
approval: Approved
approver: 当前会话用户
approval_date: 2026-12-28
approval_evidence: 用户明确回复“批准 S2 规格并登记我为批准人”，随后回复“批准 S3 规格并登记我为批准人”，含 TASK-003～006，不含 S4 或签收
implementation_status: Complete
validation_status: PASS
release_status: Accepted
canonical_spec: specs/product/timing-calibration/spec.md
requirements_version: 3
---

# v0.1.3 时钟精度、校准与低延迟反馈

## 1. 范围与授权

2026-12-28 用户要求编写配套文档并更新路线图，暂不编码和测试。随后用户要求“按项目驱动分阶段完成v0.1.3迭代，每阶段后等待”。首次授权覆盖 S1 评审与定稿。后续用户明确批准 S2 规格及只读 hit 标记，登记依据见页首。用户随后批准 S3。TASK-003～006 实现完成。用户随后要求“继续完成v0.1.3 S4，完成后等待”，TASK-007 已执行并通过。2026-12-28 当前会话用户明确签收 v0.1.3，见[签收记录](validation.md)。TASK-008 已归档，未发布。以[系统规格](../../../SPEC.md)、[内核](../rhythm-kernel/spec.md)、[输入可靠性 §4.9](../input-reliability/spec.md)和[运行时可靠性 §2～5](../runtime-reliability/spec.md)为基线，未明确变更的契约继续适用。

玩家在开局前根据听到的节拍调整触摸时间或画面位置，试用并可一键归零。开发者能区分设备时间戳漂移、输入等待与画面提交耗时。触摸提示不承诺命中。首版不改音频播放速率、PCM、规则窗口、计分或故障恢复，不引入自动时钟纠偏、设备画像、跨进程配置同步、Hold 或外部仪器测量要求。

| 需求编号 | 内容 | 优先级 | 验收 |
|---|---|---|---|
| PROD-TIMING-CALIBRATION-REQ-001 | 按连续播放区间量化时钟漂移、抖动与样本质量 | P1 | AC-001 |
| PROD-TIMING-CALIBRATION-REQ-002 | 独立量化触摸、预览、判定和绘制路径 | P1 | AC-002 |
| PROD-TIMING-CALIBRATION-REQ-003 | 提供节拍试校、手动调整、确认和归零 | P1 | AC-003 |
| PROD-TIMING-CALIBRATION-REQ-004 | 明确偏移作用域，保持顺序、水位和 Replay 确定性 | P0 | AC-004 |
| PROD-TIMING-CALIBRATION-REQ-005 | 提供可关闭的低延迟触摸提示，隔离判定与生命周期 | P1 | AC-005 |
| PROD-TIMING-CALIBRATION-REQ-006 | 保持历史轨迹、实时路径、诊断预算和真机回归 | P0 | AC-006 |

## 2. 时钟与延迟测量

所有时刻使用有符号 64 位纳秒，报告换算到 ms，统计前不舍入。仅比较同一单调 host 时间域的时刻。使用已有 update 的设备采样对 (h,s)，h 为设备时间戳，s 为对应音频位置。按 load、start、resume、seek、暂停、结束及故障分段，明确标注音频输出路径与实际刷新率，未知填 unknown。切换输出路径的采集分开报告。

- 首个有效对为基准。记录采样失败、重复、host 不递增、song 回退的次数，按上述顺序独占分类。失败或异常点不替换上次有效对，song 持平且 host 前进保留并计停滞。每个有效点残差 r = (s−s₀)−(h−h₀)，段漂移 ppm = 10⁶ × r末 / (h末−h₀)，抖动报告相邻有效点 |Δr|。不足两点时派生量记 N/A。该指标衡量两条时间轴的相对变化，无法单独确定扬声器出声时刻。
- 对每个 DOWN 以同一事件号关联原始 host、平台接收、首次消费、接受提交、提示首次提交绘制及命中结果首次提交绘制。分别报告原始到接收、接收到消费、消费到接受、接收到提示、接受到结果。绘制边界取对应帧成功提交返回后的单调时刻。无对应命中、拒绝、清理、丢帧、采集不完整分别计数，禁止用零补齐或把下一条判定归给本次触摸。负间隔记异常并排除。没有可视结果路径时该指标记 N/A。
- 每项按场景列总数、有效数、缺失原因、P50/P95/P99 和最大值。分位数取升序第 ceil(p×N) 项，空集记 N/A。报告明确区分软件提交、屏幕实际显示、物理触摸和音频输出。没有外部同步证据不得声称测得端到端物理延迟。

## 3. 试校与配置

在 Harmony 开局前提供独立试校页。音频为时间参考，分别调节触摸相对音频的偏差 B 和画面相对音频的提前量 V。二者均为整数毫秒，闭区间 [−150,150]，步长 1，默认 0。预览开关默认关闭。仅允许在无活动局时确认设置，下一次成功 load 锁定快照至本局结束，暂停、恢复及 seek 不改变。仅保留在当前进程。取消丢弃草稿，归零将草稿恢复默认，确认才生效。非整数、非有限或越界值返回 InvalidArgument，局内修改返回 InvalidState，失败不部分应用。

1. 以独立节拍音和音频时钟提供 4 拍预备及 16 拍采样，间隔 500 ms。按未校正的映射时间匹配最近目标拍，仅使用 ±200 ms 闭区间内的首个 DOWN，每拍至多一个样本。预备拍不统计。分别展示有效、漏拍、重复及窗外次数。
2. 有效拍至少 12 个时，建议 B 取“触摸映射时间减目标时间”的中位数，偶数取中间两项均值，换算 ms 四舍五入，半数远离零。显示绝对中位差供判断稳定性。建议越界或样本不足时提示重试，不自动截断或覆盖旧值。V 由用户对照节拍手动调节。试校不写正式分数或 Replay。
3. 试校中断、采样映射失败或切后台时终止本轮，保留上次已确认设置。恢复后显式重试。提示用户更换音频输出后重新试校。建议值包含个人反应偏差，不标注为设备硬件延迟。

## 4. 时间域与兼容边界

以下公式先将 B、V 换算成纳秒。D 为音频时长，G 为既有 40 ms 余量，W 为帧初已提交水位。仅 Harmony Play 和显式采用同策略的离线注入使用 B。V 仅影响 Harmony 谱面绘制，绘制位置为 clamp(now + V, 0, D)。正 V 让画面提前，原始时钟、音频、健康监测和输入映射均不改变。

- 先按原契约检查 epoch 和映射合法性。原映射 m 与原始 host 保留，判定时间 t = m − B，首次消费计算一次。例：目标 1000 ms、m 为 1030 ms、B 为 +30 ms，按 1000 ms 判定。负 B 将过早触摸向后移。候选 t 超出合法时间域时拒绝并单列校准越界原因，不钳制到首尾。合法 t < W 仍按 LateInput 拒绝，等于 W 可接受。各 phase 同一规则。
- 非结束帧 H = max(W, now − G − max(B,0))，结束帧 H = D。沿用按 (t,FIFO) 排序、容量和重排策略。正 B 同步延后超时水位，防止补偿后的有效输入在正常分发时额外迟到。负 B 不提前推进判定，未来输入按 t 等待。零偏移与 v0.1.2 等价。普通帧首次到期条件为 t ≤ H，即 t = W 或 now ≥ t + G + max(B,0)，另计更新间隔和原 EOF 例外，报告增加的等待及队列压力。
- 启动及 seek 前不得用偏移跨越 epoch。seek 仍按歌曲目标重建已提交事件并清理暂存。沿用原 EOF 条件、第八次兜底和故障优先级，不为校准延长收音。结束快照内 t ≤ D 的合法候选提交，t > D 清理。结束后才到达的触摸不补录。试校页提示首尾可能无法补偿。
- Play Replay 仅写已接受的 t，格式和规则版本不变。Replay、AutoPlay、普通 Headless 不重复应用 B。旧原始轨迹按各自策略重现。增加 v0.1.3-timing 策略，记录 B、V、预览开关、原映射和校正结果，禁止猜测缺失配置或混用旧标识。新策略的字段、版本、异常原因、关联方式和预算见 §8。

## 5. 触摸提示

开启后，对 Playing 的 Harmony Play 已转交 Session 且成功入队的 DOWN，在其后第一帧可绘制且未中断的场景中提交一次中性位置提示。按事件号区分同指复用。提示只表示收到触摸，无分数、等级或音效。提交前若已知拒绝或发生生命周期清理则撤销。已显示后才拒绝无需回滚，不得显示命中。暂停、seek、stop、结束、故障、后台或 Surface 销毁时清空，恢复不补画。提示容量不足仅记录提示丢弃，不反压输入。预览开关不得改变接受序列、规则、Replay、时钟查询或故障结果。

## 6. 验收

| 编号 | 通过条件 |
|---|---|
| PROD-TIMING-CALIBRATION-AC-001 | 合成恒速、已知漂移、异常样本和重锚数据按 §2 独立复算一致，无跨段差分 |
| PROD-TIMING-CALIBRATION-AC-002 | 固定时间序列可复算各阶段统计，缺失、异常和有效样本逐项对账。真机按实际模式报告分布与测量边界 |
| PROD-TIMING-CALIBRATION-AC-003 | §3 各样本边界、符号、确认、取消、归零及中断符合预期，试校不污染正式局 |
| PROD-TIMING-CALIBRATION-AC-004 | 零配置对照逐项一致，正负偏移下顺序、水位、开头、seek 和 EOF 符合 §4。不同本地设置回放同一 Replay 得到相同完整判定与分数 |
| PROD-TIMING-CALIBRATION-AC-005 | 无提示溢出的可绘制对照中，符合 §5 的事件全部首帧提交且仅一次。至少一组真机样本证明提示早于正式接受，开关对照使用相同原调度验证结果一致 |
| PROD-TIMING-CALIBRATION-AC-006 | 三种历史策略及新策略可重现，坏数据按契约拒绝。核心、时钟故障、架构、实时路径及真机性能通过既有门限，不扩大既有采集预算，必要设备证据齐全 |

## 7. 阶段与未决项

S1～S5 是依次执行的 Workflow Step，每阶段结束后等待用户指令。S1～S3 是产生规格或实现的 Action Step。各阶段的 Validation Gate 依次为 TEST-001 静态评审通过、合成观测和默认对照通过、试校与补偿及提示和兼容测试通过、全部 AC 通过、签收证据与归档可追溯。S5 是用户明确签收后保存证据的 Recording Step。

S1 已评审。用户随后要求“继续完成v0.1.3 S2，完成后等待”，范围限 TASK-002。用户随后要求“继续完成v0.1.3 S3，完成后等待”，批准范围为 TASK-003～006。参见[任务](tasks.md)、[测试计划](test-plan.md)和[验证记录](validation.md)。

## 8. S1 定稿补充

### 8.1 设置与边界

- Harmony 控制入口 setTiming(inputOffsetMs, visualOffsetMs, previewEnabled) 同步返回既有 Error。前两项为 number，第三项为 boolean，禁止类型转换。先校验字段及参数个数，再检查状态。只允许无已加载局、已停止或已结束且试校已退出时设置。已加载待开始、播放、暂停、故障未清理和试校期间均拒绝。失败保留原快照。加载失败不消耗已确认设置。正式局与试校独占音频，冲突返回 InvalidState。Replay、AutoPlay 仅使用显示偏移，提示仅限 Play。
- 试校以 PCM 起点为零，第 k 拍目标为 k × 500 ms（k=1…20），最后一拍后保留 500 ms。按接收顺序匹配，预备窗内忽略，其他未匹配 DOWN 算窗外，非 DOWN 忽略。MAD 取各偏差距未舍入中位数的绝对值的中位数。建议只写入用户选择采纳的草稿。试听以草稿 V 显示节拍，B 不参与采样。退出、失去 Surface、音频失败或检测到输出切换均终止并释放资源，不自动恢复。
- m 合法后先以带符号纳秒计算 t。t 不在内核 [0, 86400 s] 时返回 InvalidArgument/calibration_out_of_range，先于水位检查。D < t ≤ 86400 s 仍按未来事件暂存，EOF 记 cleared/lifecycle_clear。t = W 本帧到期，包括起始水位和 seek 边界。原 maxInputDelay 仍用 now−m。显示偏移不影响 UI 状态与进度；提示坐标使用原归一化位置。
- 提示容量为 2048 个待绘 DOWN，按 Session 成功入队顺序追加。满时丢新提示，计 previewDropped，已撤销或成功提交即释放。首个可绘制帧指入队后首次纳入绘制快照、场景有效且交换成功的帧。失败可在下一帧重试，生命周期清理优先。无采集时也保留独立事件身份。

### 8.2 观测边界

只取 Playing update 的显式 clockSample，不取 position 内部查询、插值或 anchor。重复指与上一有效对完全相同。重锚或已知输出切换重新分段。接收取回调入口，消费取首次出队，接受取 feed 返回，提交取 eglSwapBuffers 返回成功后的首次单调读数。失败帧不算提交。时间域未证实一致时相应间隔记 unknownClock，禁止自行平移。记录计时分辨率和采集开关对照，不从帧率推算误差。

各间隔以全部已记录 DOWN 为分母。端点齐全时按非负有效或 negative 统计。缺端点时依次取首个适用原因 incomplete、disabled、overflow、rejected、cleared、noHit、noVisual、frameFailed、pending。unknownClock 优先于计算差值。disabled 仅用于关闭的提示，noVisual 用于没有可关联结果绘制路径的命中，frameFailed 须有对应失败尝试。每项总数等于有效、异常及各缺失数之和，采集丢失另列，残缺轨迹不得用于完整性验收。提示早于接受仅统计两端有效且提示时刻严格更小的事件。

### 8.3 轨迹增量与预算

继承[输入轨迹 §4.2～4.10](../input-reliability/spec.md)及[运行时 §5.1](../runtime-reliability/spec.md)。traceVersion=1，captureConfig.policy 与 provenance.policyVersion 同为 v0.1.3-timing，G 不含 B。旧 observe、reorder、runtime 分支保持各自精确键与行为，禁止新字段。以下增量只用于新策略，沿用原 64 位十进制字符串编码。

| 位置 | 必填增量及一致性 |
|---|---|
| captureConfig | inputOffsetMs、visualOffsetMs 为 §3 范围内 JSON 整数，previewEnabled 为布尔值，取本次 load 快照，同一采集期间重载须使用同一配置，跨配置采集标记不完整，变更须另开采集 |
| input | mappedSongTime 仍为 m。correctedSongTime 为 i64，映射未成功时为 null，成功后固定为 t，越界也保留。acceptedHostTime 为 i64，仅 accepted 终态非空，其余为 null。hit 仅 accepted DOWN 为布尔值，表示该次 feed 是否增加 ReferenceGame 的 perfect 数，其他记录为 null。reason 增加 calibration_out_of_range |
| timing | 使用运行记录公共键，来源 session。eventSequence 为 DOWN 的 u64 引用，kind 之外以 metric 区分 preview、result、overflow、previewFailed、resultFailed。frameSequence 为局内从 1 递增的 u64 绘制尝试号，submitHostTime 为成功提交的 i64。失败尝试仅 submitHostTime 为 null，overflow 两项均为 null。失败按事件、类别、帧去重，其余每事件每类至多一次，preview 与 overflow 互斥，result 须关联已接受且命中的事件 |
| summary | previewDropped、failedFrames 为 u64，分别累计提示溢出及场景交换失败。完整采集时前者须等于 overflow 记录数 |

未知版本或策略不匹配报 TraceUnsupportedVersion，键错误报 TraceInvalidSchema，越界、重复或校正不符报 TraceInvalidValue，断链报 TraceMissingReference，缺记录或汇总不符报 TraceIncomplete。离线按记录快照重算排序、终态、完整判定与分数。观测时刻、绘制和提示溢出仅做一致性校验及统计，不注入决策。统计输出按场景、段、指标给出 §2 的计数和分布，缺失派生量 JSON 用 null，展示为 N/A。

沿用双源各 65536 槽，每槽含对齐与标记 ≤256 B。新增 timing 共用 Session 槽。采集附加内存含关联表和计数器 ≤1 MiB，总计 ≤33 MiB。提示队列独立预分配 ≤64 KiB，不得放置诊断载荷。采集满按原契约标记不完整，不影响提示、输入或故障。热路径不新增堆分配、阻塞锁、文件操作或额外音频查询。

### 8.4 S2 观测范围

新策略须显式选择，S2 实机采集仅支持默认快照，不生成提示或结果图形。hit 只读计分前后差值，避免将同帧超时当成命中。既有设备采样和接收时间复用原记录。每份统计输入限定单一场景、输出路径和刷新率，变更时另采。离线工具按 runId 标识场景，未提供音频路径记 unknown。原始触摸与接收的同域性须显式确认，否则该项记 unknownClock。其余平台端点采用相同单调读钟。跨策略重现与严格全量解析见 S3。
