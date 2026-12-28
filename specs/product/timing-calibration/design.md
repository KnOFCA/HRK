# v0.1.3 设计（S3 已实现）

## S3 实现

- TASK-003 由 [ArkTS 页面](../../../src/app/harmony/entry/src/main/ets/pages/Index.ets)维护草稿，打开校准前停止 Ready 局，取消或确认后重新加载 Play。已确认设置存在 [Composition](../../../src/app/composition.h)，正式局成功加载时复制。试校使用独立输入队列、音频实例、[采样器](../../../src/app/calibration.h)和映射锚点。输出切换、异常信号、采样或映射失败、停滞、后台和 Surface 销毁均终止试校。测量采用 PCM 帧位置，MAD 以未舍入中位数计算。
- TASK-004 [Session](../../../src/kernel/gameplay/session.cpp)首次映射时保留 m 与 t，用 t 比较帧初水位、排序和提交。正偏移延后普通水位，EOF 判据不变。显示偏移只传给谱面渲染器。普通 Replay 始终按已有判定时间执行。
- TASK-005 在成功入队后保存 DOWN 的事件号和坐标。无轨迹时按局递增编号。绘制采用两条交叉短线。Harmony 在交换返回时记录同帧共用的提交时间，失败时暂留。释放触点不撤销提示。拒绝和生命周期清理会撤销未提交项。原 ReferenceGame 没有可关联命中结果的绘制对象，继续报告 noVisual。
- TASK-006 [校验器](../../../tools/input-trace/trace.h)先检查完整原件。[重放器](../../../tools/input-trace/runner.h)在副本中移除绘制记录并重编号引用，恢复输入与显示偏移，禁止向判定注入提示结果。比较跳过按次采集的 host 时刻，仍核对校正、终态、hit 和规则结果。保留原件用于绘制统计。[采集构建脚本](../../../tools/harmony/build-input-capture.py)加 --timing 后先打开设置页，确认后采集正式局。

## S2 实现

[组合层](../../../src/app/composition.cpp)只对显式请求启用 timing，并沿用运行时监测。独立采集包在[原构建脚本](../../../tools/harmony/build-input-capture.py)增加 --timing。接收、消费及音频查询复用既有记录。[Session](../../../src/kernel/gameplay/session.cpp)在 feed 返回后读钟，比较本次 DOWN 前后的 perfect 数。既有渲染器没有可关联的结果对象，交换失败只累加整帧计数。

[统计工具](../../../tools/input-trace/timing.mjs)按 epoch 切分显式采样，使用 BigInt 做时间差和分位排序，最后转为 ms。事件按 eventSequence 对齐。单份轨迹用 `node tools/input-trace/timing.mjs FILE --output=ROUTE` 输出 JSON，ROUTE 为音频输出路径。仅在已确认触摸与接收时钟同域时追加 --shared-clock。

行为和验收以[规格](spec.md)为准。基线为 [v0.1.2 签收记录](../runtime-reliability/validation.md)。旧版启动与恢复时过早输入可能被拒绝，校准不得绕开已有保护。

## 1. 数据流和职责

| 环节 | 计划落点 | 设计意图 |
|---|---|---|
| 音频采样 | [Harmony 后端](../../../src/platform/harmony/backend.cpp)、[时钟](../../../src/kernel/time/time.cpp) | 从已有采样旁路记录设备时间对，避免增加 position 或 clockSample 调用。保持健康计时独立 |
| 局前设置 | [Harmony 页面](../../../src/app/harmony/entry/src/main/ets/pages/Index.ets)、[Native 入口](../../../src/platform/harmony/entry.cpp) | 页面维护草稿。Native 在控制路径校验完整快照，成功加载后供本局只读使用 |
| 试校 | Harmony 组合层与独立采样上下文 | 预生成节拍 PCM，按实际音频帧位置标记目标。复用时间映射，隔离正式 Session、采集与计分。退出时释放资源 |
| 判定 | [Session](../../../src/kernel/gameplay/session.cpp) | 映射后、重排前生成判定时间。原始时间供调查，校正时间贯穿排序、提交、规则和 Replay |
| 视觉 | Session 渲染入口与 Harmony 绘制层 | 谱面使用独立显示时间。中性提示走同帧覆盖层，通过事件号追踪首次绘制，不调用规则或合成输入 |
| 观测与重放 | [InputTrace](../../../src/kernel/diagnostics/input_trace.cpp)、[轨迹工具](../../../tools/input-trace/main.cpp) | 记录固定大小数据，离线计算统计。按策略恢复配置，分开比较输入决策与绘制观测 |

## 2. 关键取舍

**音频作为参考。** 触摸相对节拍的偏差包含设备、传输和人因，无法由单次敲击拆分。先提供输入和画面两个独立调节量，保持 PCM、时间轴及设备健康监测稳定。漂移数据用于判断后续是否有必要研究时钟纠偏。

**重排时序。** 以规格 §4 为准。若向前修正输入却沿用原水位，稳定分发的迟按也可能越过已提交边界。相应延后水位能保留这部分候选，代价是暂存增加。容量推导见 §3，动态验证见 TEST-005。负偏移产生未来事件时复用原暂存机制。

**独立反馈。** 按一次输入的身份关联提示、实际接受及可见判定。提示不依赖触点仍处于按下状态，避免同帧 DOWN/UP 吞掉短按。提前显示的提示不能回填为命中。正式结果若无可识别的渲染对象，按规格记录缺失。

**可重复性。** 观测开关不参与映射、规则和重排决策。使用预分配缓冲，回调不做排序统计、文件 I/O 或配置解析。优先复用既有事件序号。无轨迹时采用局内唯一序号。离线将绘制记录与原事件关联，不从 FPS 推算物理显示延迟。

## 3. S1 评审结论

### 等待与暂存

按[规格 §4、§8](spec.md)代入 t=m−B。对 t>W、正常匀速且无 EOF 的事件，理论到期点相对 m 为 G+max(−B,0)。下表均为 ms，消费晚于到期时取首次消费帧。分发、帧调度、映射误差和停帧须另测。

| B | 水位相对 now 的滞后（未被 W 限制） | 相对 m 到期 | m 在 [0,D] 内且 t 在曲内的区间 |
|---|---|---|---|
| +150 | 190 | 40 | [150,D] |
| 0 | 40 | 40 | [0,D] |
| −150 | 40 | 190 | [0,D−150] |

正偏移延后规则超时，但同一原始输入的到期点不变。负偏移会延长暂存。D 小于偏移绝对值时对应区间为空，等于时只剩一个端点。以 10 指各 240 次/s 的均匀 MOVE 为压力模型，40/190 ms 窗各约 96/456 条。该估算不覆盖突发、未来时间戳和音频停滞。保留原 2048 暂存与 2048 新输入合并空间，超限按原顺序拒绝。先保留草案范围，若实测不足，须重新评审范围。

### 接口与观测

沿用 C++17 与原后端接口。设置通过 Harmony 控制层和组合层传值，内部保留快照。试校只在控制路径创建独立 PCM 和音频上下文，退出先停回调再释放。500 ms 周期在两侧匹配窗之间留出 100 ms 空隙。1 ms 步长是调节粒度，不表示设备精度。

[音频与渲染后端](../../../src/platform/harmony/backend.cpp)中 position 内部也会查询设备，不能与显式 clockSample 重复计数。现有 end 丢弃交换返回值，需在 Harmony 内部取得结果并关联该帧事件，无需改变公共渲染接口。[单调计时](../../../src/kernel/base/base.cpp)使用 steady_clock，须在设备上核对与 CLOCK_MONOTONIC 及触摸时间戳的关系。记录交换返回到读钟的调度不确定性。无法证明物理显示、出声时间或未关联的命中绘制。

[轨迹槽](../../../src/kernel/diagnostics/input_trace.h)复用 union，独立 timing 记录避免扩展每条输入的绘制数组。2048 个提示各最多 32 B，保存事件号、位置及内部状态。新增诊断关联空间与原计数器合并核算，S2 以 sizeof、静态断言和分配统计复核。S2 建立观测，完整新策略解析与重现由 S3 TASK-006 交付。
