# 从文档重建到 v0.3.0 S5 的变更明细

下文按原时间线保留，包括已被后续决定取代的计划和签收前状态。[返回变更记录](../changes/CHANGELOG.md)。

## 2026-12-30 v0.3.0 S5 阶段签收

- 用户明确批准[带阻塞项的阶段签收](../acceptance/v0.3.0.md)。保留 AC-006 真人辨识失败及复测要求，整体验收仍为 FAIL，未发布。

## 2026-12-30 v0.3.0 S5 带阻塞项归档（签收前）

- 按用户指令归档阶段材料，保留 AC-006 真人辨识失败及未覆盖的换手场景。AC-001～005 PASS，整体验收 FAIL，未签收、未发布。见[阻塞记录](../acceptance/v0.3.0.md)。

## 2026-12-30 v0.3.0 S4 真人测试

- 三轮真人记录均通过回放一致性校验。参与者报告移动和显示过快，未形成有效换手。AC-006 未通过，按用户指令结束测试，已恢复普通签名包。见[记录](../../specs/product/gesture-reference/validation.md)。

## 2026-12-30 v0.3.0 S4 验证

- 用户批准 S3。主机及设备回放、三轮触摸注入和四模块性能检查已执行。AC-006 真人换手和辨识按用户指示暂缓，详见[验证记录](../../specs/product/gesture-reference/validation.md)。未进入 S5。
- 复用测试分配计数器检查手势实时路径，修正 Linux 回放测试的逻辑运算符括号警告。

## 2026-12-30 v0.3.0 S3 双端接入

- 已登记 S2 批准。接入 Harmony 练习、手势引导、换手显示、逐项结算及策略隔离。双端构建和主机控制重建通过，见[验证记录](../../specs/product/gesture-reference/validation.md)。未安装或运行设备包。

## 2026-12-30 v0.3.0 S2 主机规则

- 用户批准 S1。新增 gesture 模块、混合谱面、三类手势与换手判定、AutoPlay 和主机测试。Debug、Release 均通过 16 项回归，见[记录](../../specs/product/gesture-reference/validation.md)。尚未进入 S3。

## 2026-12-30 v0.3.0 S1 技术评审

- 明确手势仲裁、容量、策略隔离和设备样例，见[评审记录](../../specs/product/gesture-reference/validation.md)。等待批准，未进入 S2。

## 2026-12-30 v0.3.0 文档规划

- 新增[手势参考模块](../../specs/product/gesture-reference/spec.md)规格、设计、任务、测试计划及验证记录，更新系统索引与[后续路线](../ROADMAP.md)。
- Slide、Flick、Trace 和换手策略待评审。保留 v0.2.0 签收基线与 v0.1.4fix 独立复测。本轮未编码或测试。

## 2026-12-30 v0.2.0 S5 签收归档

- 用户批准 S4 六项验收并签收 v0.2.0。TASK-001～008 完成，Accepted，未发布。
- [签收清单](../../evidence/PROD-ARC/2026-12-30-task008/manifest.json)固定实现基线 b0a9ef9，保留[验证限制](../../specs/product/arc-reference/validation.md)。v0.1.4fix 的阻塞项仍单独跟踪。

## 2026-12-30 v0.2.0 S4 验收与显示修正

- DAL-W20 首测发现起按提示不清、视口过宽。Arc 限制宽高比，增加固定白色起点短线和收拢提示，判定和录制不变。
- 补充实时分配与录制容量测试。三组主机回归、三模块性能、真人辨识与回放对照通过。[S4 验收记录](../../specs/product/arc-reference/validation.md)保留两轮结果及测量限制。

## 2026-12-29 v0.2.0 S3 双端集成

- 接入 Arc 固定相机投影、GLES 深度批次、Headless 几何摘要和 Harmony 三模块切换。新增单指与双指交叉练习、分模块回放和逐项结算。
- 离线工具识别独立的 Arc 策略，检查身份、结果原因和中断。构建与合成数据对照见[验证记录](../../specs/product/arc-reference/validation.md)，未做设备验收。

## 2026-12-29 v0.2.0 S2 主机实现

- 用户批准 S1。新增 Headless 的 arc 模块、双轨交叉样例、轨迹编译、检查点判定、终态原因和 AutoPlay，复用 Replay v2 中断与重建。
- Mania 和 Arc 共用基础 JSON 解析器。见[验证记录](../../specs/product/arc-reference/validation.md)。尚未接入 Harmony 场景与采集工具。

## 2026-12-29 v0.2.0 S1 规格评审

- 新增 [Arc 参考模块](../../specs/product/arc-reference/spec.md)规格、设计、任务、测试计划与验证记录，更新系统索引和[路线图](../ROADMAP.md)。
- 连续触摸、双指跟踪与 3D 场景已完成技术评审，待批准。保留 v0.1.4fix 可读性复测。本轮仅修改文档，未编码或执行产品测试。

## 2026-12-29 v0.1.4fix S5 带阻塞项签收

- 新增 [Mania 真人可玩性与判定反馈](../../specs/product/mania-feedback/spec.md)五件套及[两局全 MISS 调查底稿](../../specs/product/mania-feedback/investigation.md)，记录八项判定与对应输入。
- 更新系统索引与[后续路线](../ROADMAP.md)，保留 v0.1.4 签收基线。已复现两局录制，增加局前说明、可关闭的持有与终态标记、逐项结算和重试。规则与 Replay 格式保持不变。真人对照发现反馈难以看清，[S5 阶段签收](../acceptance/v0.1.4fix.md)保留 AC-006，产品验收仍为 BLOCKED，未发布。

## 2026-12-29 v0.1.4 S5 签收归档

- 用户批准 S4 验收，TASK-008 完成。已核对 S2～S4 证据，建立本地验证标签，更新[签收记录](../../specs/product/mania-reference/validation.md)和[路线图](../ROADMAP.md)。未发布。

## 2026-12-29 v0.1.4 S4 验证

- [主机与真机验证](../../specs/product/mania-reference/validation.md)通过。增加 Mania 实时路径分配检查、录制前缀重建、设备轨迹核对和八轨性能场景。
- 已恢复标准签名包。DAL-W20 在 120 Hz 请求下仍以 60 Hz 运行，未证明持续 120 FPS。等待签收。

## 2026-12-29 v0.1.4 S3 双端集成

- 增加 Play 暂停与定位中断、Replay v2 及逐操作轨迹核对，保留 ReferenceGame v1。Headless 支持显式选择回放模块。
- Harmony 接入四轨场景、节拍与双模块切换，保存时统一采集回放和结果。新增设备流程、测试和采集包入口。主机回归通过，真机验证留待 S4。

## 2026-12-28 v0.1.4 S2 主机规则

- S1 获用户批准。新增独立 Mania 模块、谱面校验、Tap 与 Hold、自动输入和 Headless 四轨样例。保留原默认入口。
- [S2 验证](../../specs/product/mania-reference/validation.md)覆盖两种主机构建及 Harmony 原生链接。尚未进入 S3。

## 2026-12-28 v0.1.4 S1 技术评审

- 明确持有中断、Replay v2、容量与异常优先级、轨迹兼容和绘制预算。待批准，未进入 S2。

## 2026-12-28 v0.1.4 文档规划

- 新增 [Mania 多轨参考规则与长按](../../specs/product/mania-reference/spec.md)规格草案、设计、任务、测试计划和验证记录，更新系统索引。
- [路线图](../ROADMAP.md)将第二模块列为当前规划，保留后续连续触摸与空间判定研究。仅修改文档，未编码或执行产品测试。

## 2026-12-28 v0.1.3 S5 签收归档

- 用户确认开场第一声无对应音符，后续对应正常，明确签收 AC-001～006。TASK-008 已归档，未发布。见[签收记录](../../specs/product/timing-calibration/validation.md)。

## 2026-12-28 v0.1.3 S4 验证

- TASK-007 主机与真机验证通过。补充试校与触摸操作脚本、分段复算、提示首帧核查和按校正时间校验 Replay。见[验证记录](../../specs/product/timing-calibration/validation.md)。
- 已恢复普通签名包。等待 S5，未签收或发布。

## 2026-12-28 v0.1.3 S3 试校与低延迟反馈

- Harmony 局前增加节拍试校、输入和画面调整、可选中性触摸提示。默认偏移为零，提示关闭。
- 新策略保存设置快照、校正时间和绘制观测。离线重放独立核对输入决策，旧策略和 Replay 格式保持兼容。[阶段验证](../../specs/product/timing-calibration/validation.md)未包含真机验收。
## 2026-12-28 v0.1.3 S2 观测与零配置对照

- 显式选择 timing 采集可导出接受时刻、命中标志、默认设置与交换失败次数。新增[统计工具](../../tools/input-trace/timing.mjs)和[主机对照](../../specs/product/timing-calibration/validation.md)。

## 2026-12-28 v0.1.3 S1 规格评审

- [规格](../../specs/product/timing-calibration/spec.md)定稿设置、时间边界、提示、轨迹和预算。[静态评审](../../specs/product/timing-calibration/validation.md)通过，等待 S2。未修改运行代码。

## 2026-12-28 v0.1.3 文档规划

- 新增[时钟精度、校准与低延迟反馈](../../specs/product/timing-calibration/spec.md)规格草案、设计、任务、测试计划和验证记录，同步系统索引。
- [路线图](../ROADMAP.md)将 v0.1.3 列为当前规划，保留 v0.1.4 多轨与长按等后续候选。本次仅更新文档，未编码或执行产品测试。

## 2026-12-28 v0.1.2 TASK-008

- 用户确认签收，AC-001～006 PASS。验证标签 `validation/PROD-RUNTIME-RELIABILITY/2026-12-28` 指向 `75d364801cd2`。见[签收记录](../../specs/product/runtime-reliability/validation.md)和[证据清单](../../evidence/PROD-RUNTIME-RELIABILITY/2026-12-28-task008/manifest.json)。未对外发布。

## 2026-12-28 v0.1.2 TASK-007

- 修正帧率采样起点，测前排队的 VSync 单列统计，窗口内慢帧全部保留。Windows、Linux sanitizer、真机生命周期、输入轨迹和性能回归通过，详见[验证记录](../../specs/product/runtime-reliability/validation.md)。待用户签收。

## 2026-12-28 v0.1.2 TASK-006

- Harmony 显示故障首因和暂停失败标记。新增 v0.1.2-runtime 采集与离线重放，保留两种旧策略。Replay 模式重放与最小化需提供原文件。见[使用说明](../../tests/INPUT_TRACE.md)和[验证记录](../../specs/product/runtime-reliability/validation.md)。

## 2026-12-27 v0.1.2 TASK-005

- 测量、刷新率请求和被拒命令保留未提交输入。后台、Surface 销毁和音频信号传递实际暂停结果，原生 status 增加首因及暂停失败标记。启动失败时仅在后端保证可重试时保留原状态。见[验证记录](../../specs/product/runtime-reliability/validation.md)。

## 2026-12-27 v0.1.2 TASK-004

- Harmony 播放中持续无进展时，在本帧消费输入前终止并保留提交结果。曲尾继续使用各模式的结束条件，暂停失败时释放音频并返回错误。见[验证记录](../../specs/product/runtime-reliability/validation.md)。

## 2026-12-27 v0.1.2 TASK-003

- 修复定位失败后的会话状态与音频资源失配，保留最后可信位置及已提交结果。拒绝定位时保留输入，旧轨迹沿用历史控制行为。见[验证记录](../../specs/product/runtime-reliability/validation.md)。

## 2026-12-27 v0.1.2 TASK-002

- 新增主机故障注入测试，记录[旧行为对照](../../specs/product/runtime-reliability/validation.md)，覆盖音频生命周期、时钟冻结和平台队列清理。生产行为不变。

## 2026-12-27 v0.1.2 TASK-001

- 完成[静态评审](../../specs/product/runtime-reliability/validation.md)，定稿故障恢复、时钟监测、清理和轨迹兼容契约，补充预期夹具。未改动运行代码。

## 2026-12-27 v0.1.2 文档规划

- 新增[运行时可靠性与异常恢复草案](../../specs/product/runtime-reliability/spec.md)及设计、任务、测试计划和验证记录，更新系统索引。
- [路线图](../ROADMAP.md)将时钟校准、Mania 与 Hold 分列为后续候选。此次仅修改文档，未编码、构建或测试。

## 2026-12-27 v0.1.1 已签收

- TASK-008 完成归档，六项验收全部通过，LI-001～004 关闭。用户已签收，未对外发布。
- 验证版本为 `ad11a345`。详见[验收记录](../../specs/product/input-reliability/validation.md)和[总清单](../../evidence/PROD-INPUT-RELIABILITY/2026-12-27-task008/manifest.json)。

## 2026-12-27 v0.1.1 TASK-007 回归

- 加入四档帧率重复 Replay 测试和设备轨迹核验工具。三轮真人、四轮注入、诊断开关性能基线、Linux sanitizer 通过，详见[验证记录](../../specs/product/input-reliability/validation.md)。等待 TASK-008 归档与签收。

## 2026-12-27 v0.1.1 TASK-006 输入修复

- Harmony Play 按映射时间稳定提交，未来事件不再阻塞后继输入。诊断与离线重放区分新旧策略，保留旧 Replay 格式。
- AC-004 主机验证通过，反馈可能延至后续帧。完整真机与性能回归待 TASK-007。详见[验证记录](../../specs/product/input-reliability/validation.md)。

## 2026-12-27 v0.1.1 TASK-005 修复评审

- [规格](../../specs/product/input-reliability/spec.md) v4 冻结 Play 提交及兼容契约，补充 ADR 和 TEST-005 预期。尚未改变运行行为。

## 2026-12-27 v0.1.1 TASK-004 调查

- 增加隔离的 Harmony 采集包构建脚本及四种 phase 的迟到对照，记录分数、判定误差与触点状态差异。真机重现 26 个 MOVE 拒绝，确认跨批次倒序与采样变化两种机制，未改动游戏策略。

## 2026-09-22 CI 治理修复

- 复现规划提交 `06df603` 的 C9 工作流术语缺失；随 TASK-001 定稿规格提交修复，保留严格治理检查。
- Actions checkout 获取完整历史与 tags，确保新归档证据的稳定引用在 CI 中可解析。
- 拆分采集代码/测试中 5 处触发 GCC misleading-indentation 的同行语句，保持行为和严格告警；构建失败输出写入 Actions 注解。

## 2026-09-21 v0.1.1 TASK-003 原始输入调查工具

- 新增主机 `hrk_trace`：严格 JSONL 验证、记录时钟/原调度重放、完整结果差异及拒绝事件依赖闭包最小化；不修改既有游戏输入策略。
- 新增 RecordedAudioBackend、五组合成单变量对照和 CLI 失败路径测试。主机 CTest 5/5、CLI 100 项与采集 28 项通过，证据见功能 validation。
- TASK-001～003 完成并提交；真人根因、S4 修复策略及整体验收仍留给后续任务。

## 2026-09-21 v0.1.1 TASK-002 输入诊断采集

- 新增默认关闭的固定容量输入轨迹，关联平台入口/队列/Session/时钟/控制/水位，按 phase、终态和 reason 独立计数；诊断失败不改变游戏行为。
- 新增冻结、超时重试和不覆盖已有文件的 JSONL 导出；Harmony Native 暴露 beginCapture/endCapture/exportCapture。
- task002/AC-001 的主机测试、旧 Replay 回归及 Native 编译通过；真实设备采集、根因调查、原始调度工具和修复仍属后续任务。证据见功能 validation。


## 2026-09-21 v0.1.1 TASK-001 调查规格定稿

- 完成 [S1 调查契约](../../specs/product/input-reliability/spec.md)：严格 JSONL、采集容量与内存预算、跨线程关联与冻结、原始调度/时钟注入、CLI 及错误语义。
- 对照现有代码审查并同步设计、任务、测试映射与导航，记录当前用户对 TASK-001 的授权。
- TASK-001 DONE；文档治理结果见 [验证记录](../../specs/product/input-reliability/validation.md)。产品未编码或运行测试，LI-001～004 与 S4 修复门禁保持未完成。

## 2026-09-20 v0.1.1 配套文档草案（未实现）

- 新增 [输入可靠性五件套](../../specs/product/input-reliability/spec.md) 与根因调查报告框架，规划 LI-001～LI-004。
- 定义原始轨迹、调查与修复评审门禁、影响评估及真机/Headless回归计划，更新系统导航。
- 按用户要求仅编辑文档；未编码、未运行构建/测试/治理检查，未创建验证证据或签收。规格 Draft、审批 Pending、实现 NotStarted、验证 NotRun、发布 NotAccepted。

## 2026-09-20 host CI 夹具修复

- 固定测试谱面 CRLF 检出，修复 Linux 上谱面原始字节哈希与既有 Replay 不一致导致的 CTest 失败。
- 两种 Git 自动换行设置下的夹具检出与完整 Headless 结果、本地 CTest 和 SDD 检查通过；远程 sanitizer 待推送后验证。详情见 [验证记录](v0.1.0.md)。

## v0.1.0 正式签收

- 实现基线已提交并推送；按用户授权完成保留已知问题的正式签收，建立 v0.1.0 版本引用。
- 登记 LateInput 根因、拒绝事件分类、判定影响及修复回归为后续优先工作。


## 2026-09-20 真人补测

- 用户实际完成触摸、双指释放、暂停恢复听感与旋转验证，两轮 Replay 与 Headless 完整一致。
- 记录 LateInput 17/3 的诊断限制，未将用户“感觉正常”作为零拒绝证据；无产品代码变更。
- 证据归档，测试后断开真机连接。

## 2026-09-20 真机非人工补测

- 使用同一最终签名包完成真机 60 Hz 基线、120 Hz 请求、自动平台输入、Replay 和生命周期验证。
- 60 秒最低 55 FPS；请求 120 Hz 实际约 90 Hz，保持条件性不支持记录。
- 证据单独归档，排除真人输入复测；结束后移除 HDC 连接并确认无已连接目标。

## v0.1.0 — 2026-09-20（验收完成，未对外发布）

- 建立 C++17 内核、接口边界、ReferenceGame、Headless 与 Harmony OHAudio / XComponent / EGL Backend。
- 实现音频时钟、原始输入时间戳、BPM 映射、判定得分、Play / Replay / AutoPlay 及版本化 Replay。
- 修复真机输入正常送达却被当作 LateInput 的问题；保留原始事件时间与 50 ms 判定窗口。
- 增加 ARM64/x86_64 HAP、签名模板隔离、主机回归、架构检查、设备导出与证据归档工具。
- 主机 92 项测试和 3 组 CTest 通过；最终模拟器 60 秒基线 p95=16.6744 ms，最低 57 FPS。
- 124 原验收用例 PASS；条件性 120 Hz 用例为 UNSUPPORTED_DEVICE。真机与模拟器范围、早期失败探测和工具警告见 [验证记录](v0.1.0.md)。

## 2026-09-19 文档基线重建

- 按 harmony-agent-template 建立 SDD 系统文档、功能五件套和治理工具。
- 迁移完整 v0.1.0 需求及验收契约，保留原章节和 TC 编号。
- 将旧实现说明、需求原件和验收证据归档并保存哈希。
- 移除旧产品代码、第三方源码、测试夹具、CI、构建配置、脚本及产物。
- 当前产品实现 NotStarted，验证 NotRun，发布 NotAccepted。
