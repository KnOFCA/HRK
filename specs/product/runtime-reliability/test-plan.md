# v0.1.2 测试计划（TEST-001～008 已执行）

通过条件只引用[规格](spec.md)。每例记录初始状态、操作序列、后端调用、时钟基准、水位、两级队列、暂存、触点、完整判断结果、分数、Replay、诊断和资源释放。固定谱面、PCM 与事件序号，保留同调度无故障对照。

| 测试编号 | 对应验收 | 计划步骤与对照 |
|---|---|---|
| PROD-RUNTIME-RELIABILITY-TEST-001 | AC-001～006 | 静态走查四条调用链，检查旧规格差异、错误优先级、策略版本与容量预算。逐项形成预期矩阵，不代替运行测试 |
| PROD-RUNTIME-RELIABILITY-TEST-002 | AC-005 | 固定虚拟时刻，分别注入创建、启动、暂停、时间戳失败及位置停滞。对比无故障脚本与普通后端，重复相同脚本并核对调用次数、首个差异及资源状态 |
| PROD-RUNTIME-RELIABILITY-TEST-003 | AC-001 | 在 Ready、Playing、Paused 执行 0、D、负值、D+1、负 host 和跨已判定音符的前后 seek。另测非法状态、创建失败和播放中重启失败。失败后依次尝试恢复、重复 stop、重新 load/start |
| PROD-RUNTIME-RELIABILITY-TEST-004 | AC-002 | 三模式分别注入无采样、陈旧采样、采样有效但位置不动。覆盖 T−1 ns、T、T+1 ns、到界推进、跨长帧、暂停超过 T、seek 后首帧、频繁 status/render 和 D−1 ns 到 D。独立验证第七、第八次 EOF 检查 |
| PROD-RUNTIME-RELIABILITY-TEST-005 | AC-003 | 各 phase 分别放在平台排队、Session 排队和跨帧暂存阶段，插入测量、刷新率成功/失败、未知命令、非法 seek，再与无命令对照。追加成功 pause、seek、stop、旧 epoch 延迟到达和同 ID 复用 |
| PROD-RUNTIME-RELIABILITY-TEST-006 | AC-004 | 显式暂停、后台、Surface 销毁、音频中断、正常 EOF、超时 EOF 分别注入暂停失败。叠加 ReplayFull，读取 control、update 及后续 status。补测重复后台、重建、start/resume 失败和重载 |
| PROD-RUNTIME-RELIABILITY-TEST-007 | AC-005 | 对旧观察策略、旧重排策略和新策略分别执行原调度重放，比较完整决策及结果。删改必填记录、提供未知版本做负例。沿用 v0.1.1 四档刷新率与 100 次 Replay 矩阵，区分实时故障和已接受事件回放 |
| PROD-RUNTIME-RELIABILITY-TEST-008 | AC-006 | Windows Debug/Release、Linux sanitizer、架构与实时路径检查。真机运行正常播放、触摸中切换刷新率、暂停恢复、seek、后台、Surface 重建、EOF 与重载。对照诊断开关的帧率与音频表现，单独标记测试包注入 |

执行入口沿用[系统测试策略](../../../TEST_PLAN.md)、[设备说明](../../../tests/DEVICE.md)及[输入可靠性基线](../input-reliability/test-plan.md)。TEST-002 使用非 Harmony 目标 hrk_runtime_faults，TEST-003 联合运行该目标和 hrk_input_trace_tests，TEST-004 由 hrk_runtime_faults 的 clockMatrix 和固定脚本验证。TEST-005 和 TEST-006 生命周期分支复用 hrk_input_trace_tests、hrk_runtime_faults 与 Harmony 共用的 runControl。TEST-006 另用 hrk_input_trace_tests 验证第八次 EOF 的 ReplayFull 叠加故障。TEST-007 用 hrk_runtime_trace、hrk_trace_cli、hrk_policy_test 和 hrk_replay_matrix，文件级重放采用 simple_sequence.json、short_test.wav 与 mixed.replay。执行方法见[主机测试](../../../tests/README.md)。设备记录实际型号、系统、包哈希、刷新率、输入来源和异常操作顺序。真机未触发罕见故障时注明覆盖边界，不以主机注入代签设备结论。

## S4 测量边界复核

沿用 v0.1.0 REQ-007。播放启动完成后执行 measure，从命令的单调时间起计满 60 秒。首个延迟投递的 VSync 可能产生于启动过程中，早于 measure 的时间戳单独登记数量和提前量，不能将采样起点倒推到准备期。第一个有效间隔从 measure 算起，之后不删除任何慢帧或暂停区间。另报启动命令耗时与恢复时长。用主机用例分别注入测前旧帧和测后 500 ms 慢帧，后者必须保留且首秒低于门限。保留原始样本并按相同条件复测。

## S1 预期夹具矩阵

以下是 TEST-002～008 的预期，实际运行结果另记。共用 tests/data/charts/single_note.json，合成 48 kHz 单声道 4 s 静音 PCM，host 起点 10 s，默认一比一映射。以歌曲时间 1 s、x=0.5 的 DOWN 为命中对照。每行从独立快照开始，时间单位为 ns，G 见 v0.1.1 §4.9。

| 测试 | 输入或注入点 | 核对结果及反例 |
|---|---|---|
| 002、003 | 三种合法状态分别 seek 到 0、D，另以 −1、D+1、负 host 和 Finished 调用 | 成功保持原状态、重锚一次。非法请求按 §2 分别拒绝，变更调用数为零，队列及 epoch 相同 |
| 002、003 | Playing 已提交命中后退到 0.5 s，分别在释放后创建、创建后重启失败。Ready/Paused 仅注入创建失败 | 失败保留一次命中和录制，Finished/seek，无存活 Renderer。对照成功后退应截断，前进到 1 s 含目标事件。失败后重试控制、两次 stop、失败 load 均不清锁，成功重载可再 start |
| 002、004 | 三模式基准固定在 1 s，分别在 T−1、T、T+1 检查。无采样与成功但冻结各跑一组，队列放入待处理事件 | 首例继续，其余在消费前 Finished/clock_stall。到 T 时推进 1 ns、长帧后推进均刷新基准。仅刷新 sampleHost 不延寿。暂停超过 T 后恢复、播放中定位均从新基准计算 |
| 004、006 | D−1 到 D 恰逢 T。Play 的 sampleSong 固定 D+G−1 或采样失败，第八次分别保持、改为 D+G | 先走 EOF，前七次等待，第八次分别超时、正常提交到 D。Replay/AutoPlay 首次到 D 即结束。status/render 不计次数 |
| 005 | DOWN 已入平台队列，插入 measure、120hz、未知命令或被拒 seek，再 poll，推进至 1 s+G。分别换成已转交、已暂存及同 ID 的 MOVE/UP/CANCEL | 与无命令对照逐事件相同，DOWN 命中。成功暂停或 seek 则清理一次，无活跃 ID，延迟旧 epoch 不得影响新 ID |
| 006 | 后台、Surface、音频信号、显式 pause 分别失败，补测非 Playing、重复回调和重建 | Playing 调用一次，失败 BackendFailure、pause/true，Surface 必释放。非 Playing 不调用，重建不续播。start/resume 失败按 retrySafe 两值分别核对原状态与终止 |
| 006 | 正常及超时 EOF 暂停失败，另在最后一项前耗尽 Replay 容量 | 前两者分别 eof_pause/true、eof_timeout/true，保留 D。容量耗尽时优先 ReplayFull，保留最后提交水位，暂停成功 Paused，失败 Finished、pause/true |
| 007 | 三策略各回放命令间隙样本，删除 check、交换后端调用、篡改 Replay 哈希、混用策略 | 旧策略保留清理，新策略保留输入。负例依次为 TraceIncomplete、TraceQueryMismatch、TraceAssetMismatch、TraceUnsupportedVersion。另核对恰满与超一槽，超限不得完整重现 |
| 008 | 同机同谱切换诊断，采集 30/60/90/120 Hz 实际可用档、启动与恢复样本 | 按 AC-006 和基线性能门限逐项核对，记录最长停滞及误报，缺必要设备证据记 BLOCKED |
