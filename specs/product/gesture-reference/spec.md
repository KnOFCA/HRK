---
id: PROD-GESTURE
legacy_ids: []
title: HRK v0.3.0 Slide、Flick、Trace 与多指换手
domain: product
spec_status: Approved
approval: Approved
approver: 当前会话用户
approval_date: 2026-12-30
approval_evidence: 用户明确回复“批准 S1，进入 S2，完成后等待”，随后回复“批准 S2，进入 S3，完成后等待”和“批准 S3，进入 S4，完成后等待”
implementation_status: Complete
validation_status: FAIL
release_status: NotAccepted
canonical_spec: specs/product/gesture-reference/spec.md
requirements_version: 2
---

# v0.3.0 Slide、Flick、Trace 与多指换手

## 1. 目标与授权

2026-12-30 用户在规划后要求“按项目驱动分阶段完成v0.3.0迭代，每阶段后等待”。S1 已完成技术评审，用户批准需求版本 2，随后逐阶段授权至 S4。用户随后要求“进入真人测试，完成后等待”，三轮后回复“结束”。用户随后指示“保留AC006的阻塞记录，然后推进到S5阶段”。2026-12-30 用户明确回复“保留AC006阻塞项，批准S5阶段签收，完成后等待”。S5 阶段已签收，AC-006 仍须按 §5 复测，产品未通过验收。本轮承接 PJSK Module 迁移研究，用独立的第四个参考模块 gesture 验证滑动跟踪、方向甩动、滑过触发和换手。首版采用自定义谱面，暂不覆盖第三方格式、资源兼容、复合尾键、动态判定线或完整游戏迁移。

遵循[系统规格](../../../SPEC.md)。复用 [Arc 的坐标、时间和检查点](../arc-reference/spec.md)、[Mania 的录制与中断](../mania-reference/spec.md)、[校准](../timing-calibration/spec.md)、[运行时恢复](../runtime-reliability/spec.md)和[输入重排](../input-reliability/spec.md)。旧模块保持原规则。Arc 的固定归属不受本轮换手规则影响。

| 需求编号 | 内容 | 优先级 | 验收 |
|---|---|---|---|
| PROD-GESTURE-REQ-001 | 双端模块选择、混合谱面及身份校验 | P0 | AC-001 |
| PROD-GESTURE-REQ-002 | Slide 跟踪、交叉与原子换手 | P0 | AC-002 |
| PROD-GESTURE-REQ-003 | Flick 有向位移和 Trace 滑过触发 | P0 | AC-003 |
| PROD-GESTURE-REQ-004 | 多指竞争、时序、校准与生命周期一致性 | P0 | AC-004 |
| PROD-GESTURE-REQ-005 | AutoPlay、Replay v2、原调度及历史兼容 | P0 | AC-005 |
| PROD-GESTURE-REQ-006 | 视觉引导、真人辨识、四模块回归与迁移评估 | P1 | AC-006 |

## 2. 装配与谱面

Headless 和 Harmony 显式选择 gesture，gameId=4、ruleVersion=1、replayVersion=2。沿用局前切换互斥与默认 ReferenceGame，未知模块返回 InvalidArgument，活动局、试校或采集期间切换返回 InvalidState。

采用 UTF-8 JSON，仅含 format（固定 hrk-gesture-1）和 notes（1～10000 项数组）。对象 type 只允许下表小写值。字段均必填，不接受额外键。EntityId 为原数组索引加一，按起点与 ID 编译，哈希按原始字节计算。

| type | 除 type 外的字段 | 含义 |
|---|---|---|
| slide | points | 2～64 个仅含 tMs、x、y 的点，按 Arc §2 的单轨约束，起止为 S、E。首版均允许换手 |
| flick | tMs、x、y、direction | 目标时间 T、起点和 left、right、up、down 四选一的方向。目标沿指定方向前移 1200 单位后须仍在视口内 |
| trace | tMs、x、y | 目标时间 T 与触发中心 |

时间为自 PCM 起点起的整数毫秒，非负。x 向右、y 向下，均为 [0,10000] 的整数。内部转为纳秒。判定窗 J=50 ms，空间半径 R=800，均含边界。定义占用区间 Slide 为 [S−J,E+J]，其余为 [T−J,T+J]。任意时刻最多两个区间重叠。为保证示例可自动演奏，起点窗相交的对象起点距离必须严格大于 2R。途中允许交叉。最晚区间终点加 1 ns 不得超出 maxTime，且须在 PCM 内。

限制原始文件 8 MiB、总路径点 200000、自动输入 1000000 条。先检查字节、类型及数量再分配。非法编码、重复键、非整数词法、时间溢出、预算超限、冲突及未知值返回 ChartParseError，音频不足返回 InvalidArgument。起点窗取实际允许 DOWN 的闭区间，Flick 只到 T。占用区间仍按完整窗口计算，同刻先计入开始再移除结束。除上述限制外不按速度或途中相交拒谱。沿用 Arc §2 的容器深度、时间上界与单轨检查数。总点数只计 Slide 点，自动输入数为全部检查数加对象数的两倍。谱面结束时间取最晚区间终点加 1 ns。已通过装配和基本参数检查时，先报谱面错误，再检查 PCM 覆盖。分配失败沿用现有资源错误处理。

## 3. 判定契约

### 3.1 时间与事件仲裁

只处理 Session 正式提交的事件。采用 Arc §3.1 的坐标量化、整数插值及平方距离。输入前推进至事件时间，到期动作按 (到期时刻,EntityId) 执行，同刻输入保持 FIFO。帧末推进至提交水位。超时在窗口右端加 1 ns 发生。每个指针最多独占一个 Slide 或待完成的 Flick，每个此类对象最多一个持有者。

- 已绑定 ID 仅驱动所属对象，重复 DOWN 忽略。未绑定 DOWN 优先匹配窗内且命中起点圆的待判对象，再尝试 Slide 换手。未绑定 MOVE 仅可匹配 Trace，即使没有可见的前置 DOWN，或同 ID 曾释放、取消或换出，也按当前样本判定。未绑定 UP/CANCEL 忽略。终态立即解除绑定，同 ID 可由下一条新 DOWN 重新起按。没有可用对象时不计分。每条输入至多触发一次起按、换手或终态，不沿用至其他对象。
- 同一优先级有多个候选时按距目标平方距离、绝对时间差、EntityId 升序选择。换手的时间差按 0 计。UP/CANCEL 不负责起按。被拒绝或清理的事件不得改变规则。
- 每个对象仅输出一次 JudgmentResult，PERFECT=1 加 100 分，MISS=2 加 0 分。inputTime 取决定终态的正式事件、到期或中断时间，error=inputTime−targetTime。Slide 未起按取 S、跟踪失败取检查点、其余取 E。其他类型取 T。模块分别保留触发原因与实际时间，不能把到期时刻解释为手指操作时间。

### 3.2 Slide 与换手

1. 在起点窗内 DOWN 命中起点圆后绑定。检查点从 S+100 ms 起每 50 ms 至 E−50 ms，取截至 c 的持有者最后位置，在 c+1 ns 检查。越界 MISS。起点、尾窗、提前释放、取消和尾部超时沿用 [Arc §3.2](../arc-reference/spec.md)。
2. 在 [S+J,E−J) 内，另一未绑定 ID 的新 DOWN 命中当前轨迹圆，且旧持有者最近位置仍在同一圆内时，允许换手。先确认新 ID 合法，再在同一事件内释放旧归属并绑定新 ID，记录新位置，保留检查进度。换手不加分，不生成模拟 UP。每条 Slide 同一纳秒最多换手一次。
3. 换手后旧 ID 的 UP/CANCEL 对新持有者无效。旧指仍可按未绑定规则参与后续事件。同刻若旧 UP 先到，则先按旧所有权结算，不追溯换手。两指路径交叉或 MOVE 本身不转移所有权。

### 3.3 Flick 与 Trace

- **Flick** 从 [T−J,T] 内命中起点圆的 DOWN 开始。仅跟踪该 ID。以量化后位置相对起按位置的位移计算，方向轴按目标方向为正，另一轴取绝对值。首次满足正向位移 ≥1200 且横向偏差 ≤ 正向位移一半的 MOVE 或 UP 在 T+J 以内即 PERFECT。未达标 MOVE 继续等待，未达标 UP 或 CANCEL 立即 MISS。未起按于 T+1 ns 超时，已起按未完成于 T+J+1 ns 超时。只按有效时间窗与位移判定，不推算设备速度。
- **Trace** 在 [T−J,T+J] 内首个未绑定 DOWN 或 MOVE 命中目标圆即 PERFECT，不独占指针。中心外静止、无新事件或两次采样跨过目标而实际采样均在圆外时不命中。超过窗口 MISS。不依据未采样路径插值。相同 ID 后续的新事件可触发其他 Trace。

按结果序号关联原因。Slide 沿用 Arc §3.2。Flick 成功为 Hit，未起按为 StartTimeout，未达标 UP 为 InsufficientGesture，取消为 Cancel，持有到期为 EndTimeout，中断为 Interrupted。Trace 为 Hit 或 StartTimeout。到期先于同纳秒事件，CANCEL 不检查位移。正常结束结果数等于对象数。

## 4. 控制、录制与显示

- 各 phase 沿用触摸偏移和重排，仅在首次映射时校准一次。视觉偏移和中性触摸提示不参与命中。Play 暂停及 seek 重建按 [Mania §4](../mania-reference/spec.md)执行。Slide 和已起按 Flick 都属于持续状态。逻辑中断按 ID 结束持有为 MISS，未触发 Trace 不受影响。Replay / AutoPlay 暂停冻结，定位重建指针归属、最近位置、检查进度、换手时间和甩动起点。stop 与故障只保留已提交前缀，EOF 按原契约收尾。
- AutoPlay 以 EntityId 为指针 ID。Slide 按 Arc 起点、检查点、终点生成 DOWN、MOVE、UP，默认不换手。Trace 在 T 生成中心 DOWN 和 UP。Flick 在 T 从中心 DOWN，在 T+25 ms 沿目标方向直接在偏移 1200 单位处生成 UP，无中间 MOVE。各轴整数除以 10000 转为 float 后按 Arc 量化须还原原值。按时间、EntityId、对象内顺序合并。另设含主动换手的独立夹具。
- 复用 [Replay v2](../mania-reference/spec.md) 的字段、顺序、大小及错误优先级。中断次数上限按 Slide 和 Flick 总数校验，模拟到该记录时须存在持续状态。换手和原因从正式输入重算，不额外写入文件。使用 v0.3.0-gesture 策略、moduleKey=gesture，沿用 [Arc §3.3](../arc-reference/spec.md) 的身份及原调度校验，模块键换为 gesture。旧策略不得静默降级或混用。
- 使用固定判定平面，触摸与绘制共用有效视口。Slide 显示引导带与当前持有标记，Flick 用箭头标方向，Trace 用独立轮廓标滑过点。换手前后标识跟随正式归属，避免用颜色作为唯一区别。局前说明三类操作与换手顺序，结算按对象给出结果和原因。模式、轨迹来源、实际刷新率与软件绘制边界分别记录。

### 4.1 接口、采集与显示边界

- 保持 IGameModule、IGameRules、IGameFeedback、JudgmentResult 和 Replay v2 布局不变。借助现有持续状态与中断接口，原因及归属留在模块内。回放不重复校准。ReplayFull、故障与 EOF 优先级沿用 [Mania §5.2](../mania-reference/spec.md)。
- traceVersion=1，captureConfig.policy 与 provenance.policyVersion 必须相同。gesture 配置仅含 gameId、ruleVersion、replayVersion 三个 u32 和 chartHash 的 u64 十进制字符串。缺键、混键、身份冲突均拒绝。沿用 65536 槽和 34603008 字节采集预算，不追加逐手势记录。离线按正式输入及控制顺序重算候选、归属及原因。采集满按 CaptureFull 处理，缺失数据不得作为一致性证据。
- 沿用 Arc §4 的有效视口映射与代际约束，视觉偏移为零时四角、中心、交叉点每轴误差 ≤1 物理像素。使用不同形状区分轨迹、箭头和空心经过点。持有标记须能对应当前触点，换手后首个呈现该状态的画面移除旧标记。提示先按新指再松旧指，不限定左右手。定位后不补播旧反馈。

## 5. 验收标准

| 编号 | 通过条件 |
|---|---|
| PROD-GESTURE-AC-001 | 合法与非法混合谱面对照符合 §2，双端身份、对象顺序、时间与错误一致，默认入口不变 |
| PROD-GESTURE-AC-002 | Slide 检查点、双指交叉、候选冲突、换手同刻反序、旧指取消和新指释放按 §3 唯一结算 |
| PROD-GESTURE-AC-003 | 四向 Flick 位移及方向边界、Trace 窗边、滑过与采样缺口符合 §3，无一条输入重复命中 |
| PROD-GESTURE-AC-004 | 正负零偏移、拒绝、暂停、定位、故障和 EOF 的归属与结果符合 §4，无残留或重复补判 |
| PROD-GESTURE-AC-005 | AutoPlay 全命中。含换手的录制在两端及 Headless 30/60/90/120 Hz 各 100 次得到相同有序结果、原因和分数。旧录制与原调度回归通过 |
| PROD-GESTURE-AC-006 | 真机覆盖三类交互与主动换手，参与者在查看调试记录前正确辨认方向、换手后的持有者及一项终态。四模块通过架构、实时路径与既有性能门限，附迁移差距表 |

## 6. 阶段与审批

S1～S5 为顺序阶段（Workflow Step）。Validation Gate 依次为 S1 规格评审与批准、S2 主机规则对照、S3 双端集成与重建对照、S4 六项验收、S5 明确签收及归档。设计、实施及验证为 Action Step，证据登记为 Recording Step。各阶段结束后等待用户指令。S1 评审范围包括 §2～4 和真机方案，批准与评审分开记录。
