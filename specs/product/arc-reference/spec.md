---
id: PROD-ARC
legacy_ids: []
title: HRK v0.2.0 连续触摸、Arc 轨迹判定与 3D 玩法场景
domain: product
spec_status: Approved
approval: Approved
approver: 当前会话用户
approval_date: 2026-12-29
approval_evidence: 用户明确回复“批准 S1，进入 S2，完成后等待”，随后要求“进入 S3，完成后等待”和“进入 S4，完成后等待”。2026-12-30 用户明确回复“批准 S4 验收，进入 S5 签收归档，完成后等待”，未授权发布
implementation_status: Complete
validation_status: PASS
release_status: Accepted
canonical_spec: specs/product/arc-reference/spec.md
requirements_version: 2
---

# v0.2.0 连续触摸、Arc 轨迹判定与 3D 玩法场景

## 1. 范围与依据

2026-12-29 用户要求分阶段完成迭代，每阶段后等待。承接[路线图](../../../docs/ROADMAP.md)中的 Arcaea Module 迁移研究，拟以原创 Arc 参考模块验证可迁移的连续触摸、空间表达和回放能力。S1 技术评审完成，以下基线已获批准。迁移研究输出为能力差距清单与原型证据，首版不承诺第三方谱面、客户端或资源兼容，不包含 ArcTap、换手、分叉、动态相机及编辑器。

继承[系统规格](../../../SPEC.md)、[输入重排](../input-reliability/spec.md)、[故障恢复](../runtime-reliability/spec.md)、[时间校准](../timing-calibration/spec.md)及[Mania 中断与录制](../mania-reference/spec.md)。[v0.1.4fix 阶段签收](../../../docs/acceptance/v0.1.4fix.md)保留 AC-006 BLOCKED。该项由原功能单独复测，新场景须独立验证可读性。

| 需求编号 | 目标 | 优先级 | 验收 |
|---|---|---|---|
| PROD-ARC-REQ-001 | 两端显式装配第三模块，编译独立轨迹谱面，保留旧入口 | P0 | AC-001 |
| PROD-ARC-REQ-002 | 按歌曲时间和二维位置判定连续轨迹，结果不依赖绘制频率 | P0 | AC-002 |
| PROD-ARC-REQ-003 | 支持两指独立跟踪、交叉、释放、取消和中断 | P0 | AC-003 |
| PROD-ARC-REQ-004 | 在 3D 场景表达时间纵深，保证判定平面与触摸坐标一致 | P0 | AC-004 |
| PROD-ARC-REQ-005 | 保持校准、控制、AutoPlay、Replay 与原调度重现一致 | P0 | AC-005 |
| PROD-ARC-REQ-006 | 完成真人可读性、设备性能、三模块兼容与迁移评估 | P1 | AC-006 |

## 2. 模块与数据契约

Headless 与 Harmony 显式选择 arc，gameId=3、ruleVersion=1、replayVersion=2。默认 ReferenceGame，沿用 Mania 模块切换互斥、加载失败与身份检查。未知模块返回 InvalidArgument，活动局、试校或采集期间切换返回 InvalidState。

- 使用 UTF-8 JSON，顶层仅含 format（固定字符串 hrk-arc-1）与 arcs（1～10000 项数组）。每项仅含 points（2～64 项数组）。点仅含 tMs、x、y 三个整数，分别为 PCM 起点后的绝对毫秒和判定平面坐标。x 向右、y 向下，范围 [0,10000]。加载后按原 arcs 索引加一分配 EntityId，chartHash 沿用原始字节算法。
- 各轨迹时间严格递增，起点 S≥0，终点 E≥S+300 ms，相邻点间隔至少 50 ms，E+50 ms+1 ns 不得超过内核 maxTime。时间统一转为有符号 64 位纳秒。谱面结束时间取所有 E+50 ms+1 ns 的最大值，音频时长 D 须覆盖。任意时刻最多两条扩展区间 [S−50 ms,E+50 ms] 重叠。两轨起点窗重叠时，起点圆不得相交或相切，途中允许交叉。
- 拒绝未知字段、重复键、缺项、非整数、越界、非法编码及不合法重叠，返回 ChartParseError。PCM 及资源错误沿用原加载契约。AutoPlay 所需事件须在既有容量内，超限在加载阶段拒绝。原始文件 ≤ 8 MiB，总点数 ≤ 200000，嵌套仅允许上述五层容器。按字节限额先拒绝，再单次解析并在插入前检查数量。整数只接受 JSON 整数词法，不接受小数或指数。时间在乘法前检查，E 最大 86399949 ms。每条检查数为 floor((E−S−150 ms)/50 ms)+1，检查总数加两倍轨迹数 ≤ 1000000。任何预算超限均为 ChartParseError。编译后再检查音频覆盖，不足返回 InvalidArgument。

## 3. 规则与可重复性

### 3.1 坐标和时间

接收 Session 正式提交的 InputEvent。归一化坐标先提升为双精度，乘 10000 后就近取整，半值向大值取整。目标 P(t) 在相邻点间按时间分段线性插值，每轴用非负整数加权和除以段长，最近取整，半值向大值。区间外取最近端点。以整数平方距离 ≤ 800² 判定在目标圆内，含边界。位置与时序都使用正式判定值，禁止从视觉画面、渲染帧率或原始未接受输入反推。

### 3.2 起按、跟踪与释放

1. 起止窗 J=50 ms，均含端点。未占用的 pointer 在 [S−J,S+J] 内 DOWN 且落入起点圆时绑定唯一对象。MOVE 不可起按，重复 DOWN 不更新已持有位置，其他 ID 不可抢占。起点超时 S+J+1 ns 仍未绑定则 MISS。
2. 检查点为 S+100 ms 起每 50 ms 一个，至 E−50 ms（含）为止。时刻 c 使用截至 c 的持有者最后一次已接受 DOWN 或 MOVE 位置，静止时沿用，无后向插值。检查在 c+1 ns 到期，确保 t=c 的全部同刻输入按 FIFO 落定。首次越界检查即 MISS，释放归属。仅保证离散检查点处的跟踪，检查点之间短暂离轨可能不可见。
3. 持有者 UP 在 [E−J,E+J] 且落入终点圆时 PERFECT，提前或位置不符为 MISS。UP 在检查点同刻时先完成所有更早检查，再以释放规则终结，取消该对象未到期检查。CANCEL 立即 MISS。到 E+J+1 ns 仍持有则 MISS。被拒绝的 MOVE 或 UP 不修改规则，后续超时、逻辑中断照常发生。
4. 每次输入前按其时间处理已到期动作，每帧输入后推进到既有水位。按 (到期时间,EntityId) 排序，同刻正式输入保持录制顺序。中断先推进至边界再按 EntityId 结束仍持有对象。终态仅一次，释放后允许同 ID 新 DOWN。每条 Arc 记一个结果，PERFECT=1 加 100 分，MISS=2 加 0 分。
5. JudgmentResult 的 targetTime 对起点超时取 S，跟踪失败取 c，其余取 E。inputTime 取实际终态输入、中断或到期时刻，error 为两者之差。按结果序号在模块内关联原因 Hit、StartTimeout、TrackingLost、EarlyUp、OffTarget、Cancel、EndTimeout、Interrupted。提前且位置不符取 EarlyUp。超时和检查失败不可显示为玩家实际松手误差。正常结束 perfect+miss 等于轨迹数，中止只计已提交前缀。

### 3.3 生命周期和回放

按 [v0.1.3 §4](../timing-calibration/spec.md)对各 phase 应用一次触摸补偿，视觉偏移仅影响绘制。Play 暂停及成功 seek 的逻辑中断沿用 [Mania §4](../mania-reference/spec.md)，按持有的 Arc 执行。Replay / AutoPlay 暂停冻结、定位重建持有及最近位置和下一检查点。故障及 stop 不补判。EOF 处理快照后推进至 D。失败优先级和截断沿用既有契约。

AutoPlay 在 S 生成起点 DOWN，每个 c 生成 P(c) 的 MOVE，在 E 生成终点 UP。pointerId 取 EntityId，同刻按 EntityId 排序。沿用 [Replay v2 §5.1](../mania-reference/spec.md)，中断数上限按 Arc 数校验。校验中断时必须模拟至当时确有持有。保持旧格式和策略隔离。本版将原仅 Mania 使用的 v2 扩展至 Arc。沿用 §5.1 的大小、顺序和错误优先级，仅将 Hold 数替换为轨迹数。原因由重算产生，不写入 v2。

采集和离线工具沿用 [Mania §5.2](../mania-reference/spec.md) 的 traceVersion、采样序号、控制记录、容量和错误映射。captureConfig.policy 与 provenance.policyVersion 同为 v0.2.0-arc，moduleKey 为 arc。模块配置键由 mania 换为 arc，仅含 gameId、ruleVersion、replayVersion（上述 u32）和 chartHash（原始字节哈希的 u64 十进制字符串）。缺键、混用两模块键、策略冲突或身份不符均拒绝，不回退到旧策略。旧策略拒绝 arc 键。按正式输入序号和控制边界重算，逐条核对结果及原因，采样缺失不可推定一致。回放不再次应用输入校准。

## 4. 3D 场景与反馈

- 建立固定相机、判定平面和时间纵深。绘制时以端点时间与显示歌曲位置的差确定深度，将轨迹采样为带状几何。正时间差向远处延伸，零深度对应当前判定平面。跨越可见区的长段须裁剪，不能只按端点可见性筛选。
- 在有效触摸视口内，判定平面上 (x,y) 投影为视口内 (x/10000,y/10000) 的归一化位置。触摸使用同一视口。以 V=0 的校准对照核对四角、中心和交叉点，投影误差每轴不超过 1 个物理像素。尺寸变化后投影与触摸映射仅在同一代视口生效。无有效 Surface 时按既有暂停及恢复契约处理。
- 以形状与文字区分待起按、已持有、失去跟踪及终态。交叉时两条路径有独立轮廓或纹理，持有标识不随另一指移动。特效不得覆盖当前目标及关键说明。局前说明移动和释放方式，结算按对象显示结果与原因。中性反馈沿用已有提示，不代表命中。
- Headless 依据相同坐标和时间生成可核对的投影与可见几何摘要。渲染失败不得改变分数、归属或录制。以有效 Surface 内容矩形为视口，原点左上，边界闭合，外部起按不参与绑定。零尺寸或代次失效暂停接收，重建资源并同步视口后才允许恢复。边缘目标裁切至视口，文字移入可见区。

### 4.1 几何与失败行为

- 对显示时刻 T，按时间裁剪各段至 [T,T+2000 ms]，交点按 §3.1 求值，零时长仅绘制目标。令 d=(t−T)/2000 ms，归一化位置 q=(x,y)/10000，固定相机投影为 (0.5,0.5)+(q−(0.5,0.5))/(1+d)，深度 d，近处优先。每段两个不透明三角形，等深时较小 EntityId 优先。最后叠加持有标识与反馈，交叉处两指使用不同形状。终态移除轨迹。头尾容差窗内仍显示需操作的端点。
- IRenderContext 新增可选批量三角形能力，默认不支持。每顶点含投影后 x、y、深度与 RGBA（float，颜色与深度在 [0,1]），允许带宽延伸到视口外，由后端裁剪。每帧一次非空轨迹提交，顶点数为 3 的倍数且 ≤ 1024，按值同步消费。Headless 按提交次序记录视口、对象 ID、裁剪后时间、各顶点及计数，跨端位置按 §4 像素误差核对。
- 缺少能力或分配失败时 Arc 场景初始化返回 BackendFailure，旧模块仍可绘制。超限、非法批次或提交失败拒绝整批，报告 BackendFailure，保留已提交结果并停止该帧场景绘制，禁止以残缺几何继续游玩。按既有故障流程重新加载。Surface 销毁释放对应资源。不得在帧内分配或写盘。

## 5. 验收标准

| 编号 | 通过条件 |
|---|---|
| PROD-ARC-AC-001 | 合法与非法矩阵符合 §2，两端得到相同身份、时间和对象序列，旧模块默认入口不变 |
| PROD-ARC-AC-002 | 插值、半值、圆边、检查点前后 1 ns 及同刻 FIFO 符合 §3，固定接受序列在不同 update 划分下结果一致 |
| PROD-ARC-AC-003 | 双指交叉、静止、越界、错指、重复、取消、超时与逻辑中断均按对象唯一结算，无串指或残留 |
| PROD-ARC-AC-004 | 投影与触摸对齐满足 §4，缩放、裁剪、交叉、Surface 重建后可操作。真机参与者能在查看调试信息前指出所持路径并解释一项实际终态 |
| PROD-ARC-AC-005 | AutoPlay 全命中，双端对同一录制及截止边界得到相同判定、顺序、原因和分数。Headless 30/60/90/120 Hz 各 100 次一致。原调度、旧格式、故障与校准回归符合基线 |
| PROD-ARC-AC-006 | 三模块通过架构、实时路径及既有设备性能门限。记录真人与注入各自证据、资源峰值、接口改动和迁移差距。旧阻塞项单列且不得代签 |

## 6. 阶段和门禁

S1～S5 为顺序阶段（Workflow Step）。S1 评审并批准范围、数据、规则、接口和基准。S2 完成主机确定性对照。S3 完成双端集成与重建。S4 逐项验收。S5 用户明确签收后归档。以上依次为 Validation Gate，未满足则不进入依赖阶段。设计、实现和验证为 Action Step，证据登记为 Recording Step。每阶段结束后等待用户指令。S1～S5 已完成，签收依据见验证记录。

相关文档见[设计](design.md)、[任务](tasks.md)、[测试计划](test-plan.md)与[验证记录](validation.md)。
