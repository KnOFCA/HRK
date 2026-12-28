# v0.1.2 验证记录

## 2026-12-28 TASK-008 / S5 签收归档

当前会话用户明确回复“确认签收 v0.1.2，完成归档”。S4 已通过 AC-001～006，v0.1.2 状态为 Approved / Approved / Complete / PASS / Accepted。未对外发布。下文保留各阶段当时的状态与首次失败记录。

验证标签 `refs/tags/validation/PROD-RUNTIME-RELIABILITY/2026-12-28` 指向 `75d364801cd26ca685a19d30afe0f484cfec9d91`，保存签收前的实现、测试、规格和设备证据。S5 只记录签收并复核归档，没有修改运行代码或重新执行设备测试。关键决策及测量修正见[设计](design.md)，各项验收依据见本页产品验收表及 TASK-007 记录。

[归档清单](../../../evidence/PROD-RUNTIME-RELIABILITY/2026-12-28-task008/manifest.json)索引七份历史清单。逐字节核对 133 个独立证据文件，TASK-007 清单 215 项全部匹配，两组统计有重叠。复核时按清单 crlf_paths 恢复工作区行尾。TASK-006 的三项旧输入由初测快照核实。TASK-001～006 另有 65 条阶段性代码或文档哈希缺少对应的独立快照，保留在 historical 字段，不计为已核实。未改写历史清单。

签收保留以下边界。启动或恢复期间过早输入可能因映射越界或早于水位被拒绝。触摸中实测 120 Hz，静态基线未证明持续 90 或 120 Hz。设备触摸采用自动注入，用户反馈为现场抽听。罕见后端故障由主机注入验证。归档检查见[执行日志](../../../evidence/PROD-RUNTIME-RELIABILITY/2026-12-28-task008/sdd.txt)。

## 初稿

2026-12-27 用户选择方案 A，仅授权文档与路线图，明确暂不编码和测试。起始参考提交为 `b40dc9b`（v0.1.1 签收归档）。初稿阶段没有实现版本、构建、测试、设备采集、自动文档检查或签收结果。此前主机测试与历史真机记录仅作背景。

## 2026-12-27 TASK-001 / TEST-001 — PASS（静态评审）

用户在当前会话要求“完成v0.1.2 task001”。授权范围为 S1，见[规格 §1](spec.md)。在 Windows 工作区对 b40dc9bc57d6436ed038593b4cd895268d71cde0 源码和本次 requirements_version=2 文档执行 Get-Content、rg 调用链走查，对照 v0.1.0 §状态与时间约束、v0.1.1 §4 和现有 tests/hrk_tests.cpp。以下均为分支推论，未声称设备触发或故障复现。

| 需求 | 旧路径证据与反例 | 审查结论 |
|---|---|---|
| REQ-001 | src/platform/harmony/backend.cpp:25–30 释放旧对象并写目标后才创建、按需启动。src/kernel/gameplay/session.cpp:83–92 遇错直接返回，未重建。参数拒绝发生在释放前，成功才截断 | Playing 可能无音频，Ready/Paused 也可能失去资源。不可用失败后的 position 恢复，按 §2 区分三类结果 |
| REQ-002 | backend.cpp:31–45 无采样沿用缓存，有采样也受 submitted 限制。session.cpp:107–120、207–216 的 EOF 等待仅覆盖到 D 后。单次采样失败不代表位置冻结，长帧也可能有进展 | 按 §3 观察 update 位置与单调时刻，独立核对 EOF。无帧回调时不能承诺检测 |
| REQ-003 | src/platform/harmony/entry.cpp:25–28、53–61 在 poll 前插入命令可清掉已入平台队列的事件。已转交的输入不受此处 clear 影响，桥接预检抛错也不经过尾部 | 旧行为符合 v0.1.1 §4.5，§4 仅对新策略改变。若 S2 证实判定丢失按 P0 跟踪 |
| REQ-004 | entry.cpp:19、39、59 丢弃嵌套暂停结果。session.cpp:55–58 显式失败仍 Playing，187、201、237、243 忽略暂停返回。暂停成功时没有此失配 | §5 区分显式、系统、EOF 与 ReplayFull。backend.h:25 中 failed_ 为持续信号，需验证处理后不重复触发 |
| REQ-005 | tools/input-trace/runner.h:283–317 按记录清理且固定 Play，src/platform/headless/recorded_audio.cpp 的查询和单个控制结果不足以表达故障阶段。旧轨迹没有健康时刻 | 核对 §5.1 策略分派、调用关联与缺项拒绝，容量推算见[设计 §3](design.md)。原 Replay 二进制格式不变 |

[预期矩阵](test-plan.md)覆盖 AC-001～006 的后续验证。S1 仅核对契约与可测试性。阈值误报、实际槽大小、资源释放和历史回放一致性均待运行验证。

首次运行 Git Bash 下的 tools/sdd/check.sh 为 FAIL，C9 指出缺少三项工作流术语，影响 lint、必需输入及模板演练。已在规格 §7 补充步骤、门禁与归档职责。

复跑 tools/sdd/check.sh PASS（FAIL=0、BLOCKED=0，验证器测试 22/22，必需输入 43/43），git diff --check PASS。工作区文档版本与 SHA-256 见[评审清单](../../../evidence/PROD-RUNTIME-RELIABILITY/2026-12-27-task001/manifest.json)。

## 2026-12-27 TASK-002 / TEST-002 — PASS（主机注入与旧行为对照）

本次用户明确要求“继续完成v0.1.2 task002”。Windows、Visual Studio 2022、C++17，沿用 S1 的 b40dc9b 生产代码。新增测试替身、脚本、构建配置及证据版本见[清单](../../../evidence/PROD-RUNTIME-RELIABILITY/2026-12-27-task002/manifest.json)。测试入口见[主机测试](../../../tests/README.md)。

- 执行 cmake -S . -B build/host，分别以 Debug、Release 执行 cmake --build build/host --config CONFIG --parallel 4 和 ctest --test-dir build/host -C CONFIG --output-on-failure。[Debug](../../../evidence/PROD-RUNTIME-RELIABILITY/2026-12-27-task002/Debug.txt) 与 [Release](../../../evidence/PROD-RUNTIME-RELIABILITY/2026-12-27-task002/Release.txt) 均 8/8 PASS，包括架构、旧轨迹及 Replay 回归。
- 首次生成目标时配置未写入，修正后编译发现缺少资源头。补齐后通过。随后加强采样对、调用次数与首个差异断言时修正 Sample 声明缺分号问题，单独重建并复跑 Debug hrk_runtime_faults 1/1 PASS，Release 全量包含最终断言。
- [15 组输出](../../../evidence/PROD-RUNTIME-RELIABILITY/2026-12-27-task002/baseline.txt)在两配置下字节一致。每组执行对照和两次独立脚本，核对逐次调用、资源状态、返回、歌曲位置、完整判定、分数与 Replay。每次结束前取快照，再显式 stop 两次核对创建释放平衡。独立的 FakeAudioBackend 与无故障脚本在提交后结果一致。tools/sdd/check.sh PASS，验证器 22/22、必需输入 43/43，git diff --check PASS。

| 场景 | 首个差异与旧行为实测 | 后续 |
|---|---|---|
| load、start、resume | 第 1、2、9 次观测分别失败，返回 BackendFailure，停在 Created、Ready、Paused，均未运行 | 当前模型只覆盖可安全重试的启动失败 |
| 已命中后回退 | 创建失败第 8 次、重启失败第 9 次。Session 仍 Playing，前者无资源，后者有资源但未运行。均保留命中，对照成功回退截断 | 状态失配 P0，TASK-003 |
| 采样缺失、位置冻结 | 与正常推进相比均从第 7 次开始不同。虚拟时间经过 1 s，四次 update 均 Ok，仍 Playing，位置 1.04 s，对照 2.04 s | TASK-004。只证明观测区间未终止 |
| 平台先入队再清理再 poll | 第一次 poll 即取不到 DOWN。与无清理对照音频调用相同，1 Perfect 变为 1 MISS，Replay 为空 | 判定丢失按 P0 跟踪，TASK-005 |
| 显式暂停、正常 EOF、超时 EOF 暂停失败 | 各自第 7、9、23 次观测不同。显式返回 BackendFailure 仍 Playing。两种 EOF 均 Finished，分别返回 Ok、BackendFailure，模拟音频仍运行 | 状态失配 P0，TASK-005～006 |

限制：使用真实 Session 和 TracedPlatformQueue，手动排列旧命令清理顺序。未运行 N-API、Surface、音频中断及真实 Renderer，无法证明驱动故障概率或设备资源状态。虚拟 host 用于脚本调度和时钟对，旧 Session 尚无健康检查。此处 PASS 只代表可重复建立旧行为基线，不表示上述缺陷已修复或 AC-005 已通过。

## 2026-12-27 TASK-003 / TEST-003 — PASS（AC-001）

用户要求“继续完成v0.1.2 task003”。Windows、Visual Studio 2022，基于 b40dc9b 和 S2 工作区，具体源文件、测试、规格及输出 SHA-256 见[清单](../../../evidence/PROD-RUNTIME-RELIABILITY/2026-12-27-task003/manifest.json)。对应[测试结果摘录](../../../evidence/PROD-RUNTIME-RELIABILITY/2026-12-27-task003/seek.txt)。

| 条款 | 操作与实际结果 |
|---|---|
| §2 拒绝及成功 | Created/Finished 拒绝定位。Ready、Playing、Paused 下 −1、D+1、负 host 不触发音频变更，0、D 及回退成功保持原状态。目标等于音符时保留目标事件。拒绝后待处理 DOWN 与 UP 正常提交，epoch 未变 |
| §2 失败及清理 | 三状态注入创建失败，Playing 另注入重启失败。均返回 BackendFailure、进入 Finished、原因 Seek，模拟资源无存活或运行实例。向前定位失败不补 MISS。对比 [S2](../../../evidence/PROD-RUNTIME-RELIABILITY/2026-12-27-task002/baseline.txt)，向后定位失败保留 1.04 s、1 Perfect、原判定及 Replay，未再查询位置。水位保持 1 s，两条待处理输入各清理一次，活跃触点归零 |
| §2 恢复 | 终止后控制拒绝，重复 stop 和失败 load 保留故障及快照。成功 load 恢复 Ready、归零、清除故障，显式 start 后再次命中 |
| 兼容 | Replay/AutoPlay 等时定位与失败回退通过，历史控制策略保持旧失败结果。旧采集器遇到新故障或 Harmony 命令层拒绝 seek 时标记不完整，避免混用策略。完整新轨迹及 Harmony 状态字段由 TASK-006 接续 |

- cmake --build build/host --config CONFIG --parallel 4，ctest --test-dir build/host -C CONFIG --output-on-failure -j 3。CONFIG 分别为 [Debug](../../../evidence/PROD-RUNTIME-RELIABILITY/2026-12-27-task003/Debug.txt) 和 [Release](../../../evidence/PROD-RUNTIME-RELIABILITY/2026-12-27-task003/Release.txt)，均 8/8 PASS。增加 Replay/AutoPlay 后复跑 Debug 的 hrk_runtime_faults、hrk_input_trace_tests，2/2 PASS。两配置最终脚本输出逐字节一致。
- cmake --build build/harmony-native --target hrk_entry --parallel 4，Harmony arm64-v8a Debug 链接 PASS。主机注入验证 Session 和资源模型，平台入口与真实 Renderer 仅编译和静态核对，未在真机触发故障，设备回归归 TASK-007。
- Git Bash tools/sdd/check.sh PASS（验证器 22/22、必需输入 43/43），git diff --check PASS。S2 的时钟、非定位命令和暂停问题仍由 TASK-004～006 处理。

## 2026-12-27 TASK-004 / TEST-004 — PASS（AC-002）

用户要求“继续完成v0.1.2 task004”。Windows、Visual Studio 2022，沿用 TASK-003 工作区，规格、设计、实现和验证器版本见[清单](../../../evidence/PROD-RUNTIME-RELIABILITY/2026-12-27-task004/manifest.json)。[主机脚本输出](../../../evidence/PROD-RUNTIME-RELIABILITY/2026-12-27-task004/runtime.txt)可与 [S2 旧行为](../../../evidence/PROD-RUNTIME-RELIABILITY/2026-12-27-task002/baseline.txt)对照。

| §3 检查 | 实际结果 |
|---|---|
| 三模式 × 无采样、陈旧采样、有效但冻结 × T−1 ns、T、T+1 ns | 27 例通过。阈值前保持 Playing，达到或超过阈值的首次 update 返回 BackendFailure，Finished / ClockStall，模拟资源已释放。判定、分数和 Replay 保持原提交结果。重复 stop 保留位置，重载可重新开始 |
| 推进和计时 | 到界推进 1 ns 和长帧后推进均通过。start、resume、播放中 seek 按完成时刻重置，参数拒绝不重置。每次 Playing update 恰好读一次健康时刻。status/render 和暂停期间不计时。旧策略即使传入虚拟时钟也不读取 |
| 曲尾分界 | D−1 ns 到 D 恰逢 T，Replay/AutoPlay 立即结束。Play 采样不足前七次等待，第八次恰达 D+G 正常结束，仍不足则 EofTimeout，均提交 D 处事件一次。暂停恢复和重新定位后从头计数 |
| EOF 暂停失败 | 三模式正常 EOF 暂停失败均返回 BackendFailure、释放模拟资源并锁存 EofPause。Play 超时叠加暂停失败保留 EofTimeout，pauseFailed 为 true。生命周期控制及 ReplayFull 组合留待 TEST-006 |

- cmake --build build/host --config CONFIG --parallel 4 和 ctest --test-dir build/host -C CONFIG --output-on-failure -j 3，[Debug](../../../evidence/PROD-RUNTIME-RELIABILITY/2026-12-27-task004/Debug.txt) 与 [Release](../../../evidence/PROD-RUNTIME-RELIABILITY/2026-12-27-task004/Release.txt) 各 8/8 PASS。补充 EOF 计数重置与回放暂停失败用例后，Debug 单独复跑 hrk_runtime_faults 1/1 PASS，Release 全量包含新增用例，两配置脚本输出一致。
- cmake --build build/harmony-native --target hrk_entry --parallel 4，arm64-v8a Debug 链接 PASS。Git Bash tools/sdd/check.sh PASS，git diff --check PASS。
- 本项仅验证主机注入及 Harmony 原生构建。无 update 时不检测停滞。新轨迹与状态展示归 TASK-006，真实设备启动和恢复时长、误报、性能归 TASK-007，未据主机结果声称真机通过。

## 2026-12-27 TASK-005 — TEST-005 / AC-003 PASS，TEST-006 生命周期分支 PASS

当前会话用户要求“继续完成v0.1.2 task005”。Windows、Visual Studio 2022，基于 TASK-004 工作区。requirements_version=3 细化 §2 启动失败保证，默认不承诺安全重试，原方法签名保持不变。见[验证清单](../../../evidence/PROD-RUNTIME-RELIABILITY/2026-12-27-task005/manifest.json)、[专项结果](../../../evidence/PROD-RUNTIME-RELIABILITY/2026-12-27-task005/control.txt)及[故障脚本输出](../../../evidence/PROD-RUNTIME-RELIABILITY/2026-12-27-task005/runtime.txt)。

| 范围 | 实际结果 |
|---|---|
| §4 保留 | 四种 phase × 平台排队、Session 排队、跨帧暂存 × 九种命令结果共 108 组，分别与无命令对照比较。测量、刷新率成功/失败/缺组件、未知命令、foreground、被拒 start/resume/seek 均未改变 epoch、提交顺序、判定、分数及活跃数。[S2](../../../evidence/PROD-RUNTIME-RELIABILITY/2026-12-27-task002/baseline.txt) 的队列清空反例在共用控制入口下得到 1 Perfect、0 MISS |
| §4 清理 | pause、seek、stop、后台、Surface 销毁、两类音频信号各清理三处未提交输入，已提交前缀保留，无重复清理或残留触点。重锚后延迟旧 UP 被拒，新 DOWN 复用相同 ID 后仍活跃 |
| §2、§5 生命周期 | 五种暂停来源分别成功和失败，10 例通过。失败返回 BackendFailure，进入 Finished，锁存 pause/true，模拟音频已释放。四条嵌套路径内外结果一致。重复后台不再暂停，前台不续播。Surface 释放动作在成功和失败时均执行。音频信号同批合并，error 优先，二次读取为空 |
| §2 启动与恢复 | start、resume 各覆盖可重试和无保证两种失败。可重试保留状态和平台输入，成功重试后清理。无保证则终止、清理并锁存首因。旧控制策略的 start/pause/seek 历史行为保持 |

- 对 Debug 和 Release 分别运行 cmake --build build/host --config CONFIG --parallel 4 和 ctest --test-dir build/host -C CONFIG --output-on-failure -j 3。[Debug](../../../evidence/PROD-RUNTIME-RELIABILITY/2026-12-27-task005/Debug.txt) 与 [Release](../../../evidence/PROD-RUNTIME-RELIABILITY/2026-12-27-task005/Release.txt) 均 8/8 PASS，最终 hrk_runtime_faults 输出字节一致。补测旧启动、暂停和导出后复跑 Debug 全量通过，专项 hrk_input_trace_tests 内部 43/43 PASS。
- cmake --build build/harmony-native --target hrk_entry --parallel 4，Harmony arm64-v8a Debug 链接 PASS。Git Bash tools/sdd/check.sh PASS，git diff --check PASS。
- 以上为主机共用控制逻辑、平台替身和原生构建证据，未在设备执行 N-API、刷新率切换、Surface 重建或驱动回调。原生 status 已提供首因和暂停标记。旧格式无法表达新控制策略，相关采集标为不完整，音频来源在内存中区分，旧 JSONL 仅保留后台暂停路径。TASK-006 仍须完成新轨迹、ArkTS 展示与 ReplayFull 等组合故障验收。真机验证归 TASK-007。

## 2026-12-28 TASK-006 — TEST-006、007 / AC-004、005 PASS

用户要求“继续完成v0.1.2 task006”。Windows / Visual Studio 2022，基于 TASK-005 工作区。requirements_version=4 增加只读音频失败阶段及默认实现，音频模块与使用方一起重编译。按[规格 §5～5.1](spec.md)执行。见[源码和证据清单](../../../evidence/PROD-RUNTIME-RELIABILITY/2026-12-28-task006/manifest.json)。

| 验证范围 | 结果 |
|---|---|
| TEST-006 生命周期、曲尾与锁存 | 显式暂停、后台、Surface 销毁和两类音频信号的暂停失败均为 BackendFailure、Finished、pause/true。后续 status 及失败加载保留首因，成功加载清锁。正常 EOF 暂停失败为 eof_pause/true，第八帧超时为 eof_timeout，暂停成败分别为 false/true。单独用 hrk_input_trace_tests 填满 Replay，第八帧提交中断叠加暂停失败时返回 ReplayFull，保留原判定和录制前缀，Finished、pause/true。容量用例超出轨迹预算，仅在主机直接验证 |
| TEST-007 轨迹和资产 | hrk_runtime_trace 生成 Play、Replay、AutoPlay 轨迹。各执行两次重放并比较完整结果，含嵌套边界、命令间隙输入、加载失败、定位创建/重启、启停与时钟停滞。Replay 最小化后用随附原文件再次重放。缺键、调用乱序、串用策略、缺基准、篡改状态和 Replay 摘要均被拒绝。Session 恰满 65536 槽仍完整，超一槽丢一条且不完整 |
| 历史兼容 | hrk_trace_cli 和 hrk_policy_test 旧观察与旧重排路径通过。hrk_replay_matrix 对 mixed.replay 在 30、60、90、120 Hz 各执行 100 次，逐项匹配预期判定和分数。实时故障轨迹在原操作边界核对，独立播完的 Replay 仅用于常规回归 |

首轮 Debug 中删除 check 后先报 TraceQueryMismatch。修正校验顺序，缺检查返回 TraceIncomplete，检查与后端调用互换返回 TraceQueryMismatch。未更改旧期望。分别运行 cmake --build build/host --config CONFIG --parallel 5 和 ctest --test-dir build/host -C CONFIG -j 4 --output-on-failure。[Debug](../../../evidence/PROD-RUNTIME-RELIABILITY/2026-12-28-task006/Debug.txt) 和 [Release](../../../evidence/PROD-RUNTIME-RELIABILITY/2026-12-28-task006/Release.txt) 均 9/9。补充命令间隙、恰超一槽与 Replay 摘要负例后，两配置专项复跑均 2/2。

cmake --build build/harmony-native --target hrk_entry --parallel 4、DevEco assembleHap 和 tools/harmony/build-input-capture.py --injected 均成功，见[构建摘要](../../../evidence/PROD-RUNTIME-RELIABILITY/2026-12-28-task006/build.txt)。Git Bash tools/sdd/check.sh 与 git diff --check 通过。未安装到设备，未验证真实回调、界面观感或设备性能。S4、签收与发布尚未执行。

## 2026-12-28 TASK-007 首轮测量复核

原 60 Hz 关诊断首秒 33 FPS、最大间隔 466.196 ms。请求 120 Hz 开诊断首秒 28 FPS、最大间隔 548.662 ms。该轮 measure 为 121562528842087 ns，第一帧 VSync 为 121561987154191 ns，提前 541.688 ms，第二帧为 121562535816031 ns。首帧对应的 update 已在 measure 之后执行。原采样器以首个到达的 VSync 时间倒推起点，错误包含启动前积压时间。关诊断轮无时序轨迹，不推断相同原因。按[测试计划](test-plan.md)修正测量工具并保留原始结果。启动开销和采样后慢帧分别核对，不改变播放行为或阈值。

## 2026-12-28 TASK-007 主机与真机构建

当前会话用户要求“继续完成v0.1.2 task007”。按 requirements_version=4 的 S4 验证。版本基于 b40dc9bc57d6436ed038593b4cd895268d71cde0，使用尚未提交的工作区，源码与编译包以内容摘要标识。测试目录中 initial 为修正前，final 为修正后。原件保留当时的规格和构建标识，后续状态更新不回写原件。

- Windows Visual Studio 2022。Debug、Release 各执行 cmake --build build/host --config CONFIG --parallel 5 与 ctest --test-dir build/host -C CONFIG -j 3 -V --output-on-failure。修正前后两个配置各 9/9。修正后核心 95 项，输入轨迹 44 项，旧 CLI 129 项检查，架构、实时分配、固定 Headless、两种旧策略以及新运行策略均通过。1000 音符在 1 秒限时内完成。Release 两组内存测试预热后各重复 100 次，计量起止均为 1363968 B。轨迹每槽 256 B，采集器报告 33622480 B。
- Linux WSL Ubuntu-class、GNU C++ 13.3。使用 git ls-files --cached --others --exclude-standard 的文件制作本地快照，解到 Linux 独立临时目录。执行 cmake -S . -B build/ci -DHRK_SANITIZE=ON -DCMAKE_BUILD_TYPE=Debug、cmake --build build/ci -j4、UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/ci -j 2 --output-on-failure。修正前后均 9/9。首次命令经双层 shell 转发时临时目录名为空，未开始构建，改用 wsl --exec bash 后通过。WSL 报 G 盘挂载失败，输入来自 D 盘。
- DAL-W20，系统版本 7.0.0.130，3036×1952。按[设备步骤](../../../tests/DEVICE.md)构建普通包、自动注入包和诊断开关各档基线包，使用 hdc install -r 覆盖安装，逐次核实安装成功消息。首次安装脚本把多行输出误判成失败，确认安装回执后改为检查合并文本。未改变系统音量。本次用户在测试过程中反馈“已试听，未听到异常”，仅为现场抽听，未逐包确认，也未量测音频波形。
- 首轮四个样本全部保留。默认 60 Hz 开/关最低 50/33 FPS，请求 120 Hz 开/关最低 28/31 FPS，四轮 p95 均小于 17 ms。两份开启轨迹可重放，窗口复算见初测 runtime-report.json。新增 REG-MEASURE-BOUNDARY 对照测前旧帧与测后真实慢帧，测后 500 ms 间隔保留，首桶仅 30 FPS。调整仅限测量边界和诊断字段，未调整 500 ms 停滞阈值或 40 ms 输入余量。

## 2026-12-28 TASK-007 / TEST-002～008 — PASS

[清单](../../../evidence/PROD-RUNTIME-RELIABILITY/2026-12-28-task007/manifest.json)对应当前工作区。见[首轮报告](../../../evidence/PROD-RUNTIME-RELIABILITY/2026-12-28-task007/initial/device/runtime-report.json)、[复测报告](../../../evidence/PROD-RUNTIME-RELIABILITY/2026-12-28-task007/final/device/runtime-report.json)、[包摘要](../../../evidence/PROD-RUNTIME-RELIABILITY/2026-12-28-task007/final/packages.json)、[Debug](../../../evidence/PROD-RUNTIME-RELIABILITY/2026-12-28-task007/final/Debug-ctest.txt)、[Release](../../../evidence/PROD-RUNTIME-RELIABILITY/2026-12-28-task007/final/Release-ctest.txt)和[Linux](../../../evidence/PROD-RUNTIME-RELIABILITY/2026-12-28-task007/final/linux.txt)。包按打包时源码和规格快照关联。定时切换包仅修改测试页面，未改变产品命令。普通包已恢复安装。

### TEST-008 帧采样与时钟

按 v0.1.0 REQ-007 准备 3 秒，播放 64 秒性能谱，逐轮保留 60 个一秒桶。下表为边界修正后的独立真机复测。每轮四次 RenderService activeMode 采样均为 60 Hz。30 和 90 为隔离包目标，操作名仍为 request_120hz。60 使用默认档。p95、最大间隔及测前提前量的单位为 ms。

| 目标 Hz | 诊断 | 间隔数 | p95 | 最低 FPS | 最大间隔 | 测前提前量 |
|---|---|---:|---:|---:|---:|---:|
| 60 | 关 | 3609 | 16.6364 | 60 | 17.2666 | 570.167 |
| 60 | 开 | 3608 | 16.6349 | 60 | 17.2721 | 531.290 |
| 120 | 关 | 3608 | 16.6303 | 60 | 17.2256 | 569.741 |
| 120 | 开 | 3609 | 16.6360 | 59 | 22.1036 | 543.682 |
| 30 | 关 | 1802 | 33.2640 | 27 | 110.2940 | 638.014 |
| 30 | 开 | 1805 | 33.2714 | 30 | 33.9220 | 420.023 |
| 90 | 关 | 3608 | 16.6344 | 60 | 17.2151 | 548.296 |
| 90 | 开 | 3609 | 16.6313 | 60 | 17.1701 | 473.336 |

默认档两轮均满足 p95 ≤20 ms、最低 ≥50 FPS。30 档应用按约 30 FPS 回调，关诊断首秒 27 帧和 110.294 ms 间隔如实保留。30 档只探测低频行为。90/120 档静态测试实际约 60 FPS，无持续 90/120 FPS 的结论。四份开启轨迹均完整、丢失 0，原调度重放逐项核对判定及得分。八份 Replay 字节一致，Headless 与设备结果相同，124 PERFECT、0 MISS、12400 分。执行 python tools/check-runtime-device.py build/rt7/final --gate 通过。

四轮开启基线及下列七轮 Play 的健康采样中，最长连续未推进检查距基准 34.177 ms。启动、恢复从完成控制至首次 progress 的最长观测分别为 47.798、18.620 ms。未发生误终止。控制本身有耗时，start 最长约 648 ms、resume 约 522 ms，均在新健康基准建立前，不能把 500 ms 停滞预算解释成命令延迟保证。未在真机制造驱动破坏、长时间冻结或暂停失败，相关结论取自主机故障注入。

### TEST-005～008 设备操作与结果

所有触控为平台注入。编号为 injected- 后缀。以下各轮执行 tools/check-device-traces.py，逐项核对接受事件二进制和设备判定，原始调度各重放 100 次，导出 Replay 在 30/60/90/120 Hz 各重放 100 次。完整决策、边界和结果一致，无诊断丢失。首轮修正前另有 1798423456409 生命周期对照，接受 4，重建前后 4.310 s。保留以下早期探测，未以顺利轮次替换。

| 运行 | 接受 / 拒绝 / 清理 | 观察 |
|---|---|---|
| 1798424427333 | 32 / 14 / 0 | 第二路点击引发 CANCEL，未进入刷新率命令。启动附近 2 DOWN、12 MOVE 映射越界，不能用该轮证明切换 |
| 1798424444257 | 0 / 4 / 0 | 启动期间 DOWN/UP 映射越界，恢复时一对事件映射至 3.988、4.147 s，早于 4.240 s 水位而拒绝 |
| 1798424474634 | 0 / 1 / 1 | 启动附近 DOWN 映射越界，切后台后 CANCEL 清理 |
| 1798424498209 | 624 / 0 / 0 | 先请求再双指滑动，实测 120 Hz |
| 1798424528160 | 1052 / 0 / 0 | 两指按下后分别约 689、676 ms 执行请求，返回 Ok。约 1.52 s 后松开，系统实测 120 Hz |
| 1798424565903 | 4 / 0 / 0 | 进入播放后注入，暂停、恢复、seek、后台、返回、Surface 销毁重建和调整尺寸后保持 4.290 s，恢复到 EOF |
| 1798424597805 | 1 / 0 / 1 | 按住切后台，DOWN 接受，CANCEL 以 inactive_drain 清理，恢复到 EOF |

前三轮拒绝均有明确的旧映射或提交水位依据，未观察到已接受事件被重复清理或判定丢失。启动和恢复等待期间提前触摸仍可能被拒绝。另在进入播放后注入复测，不修改 40 ms 余量。触摸中切换采用测试页定时触发，见[操作日志](../../../evidence/PROD-RUNTIME-RELIABILITY/2026-12-28-task007/final/device/timer-switch.txt)。[普通包重载](../../../evidence/PROD-RUNTIME-RELIABILITY/2026-12-28-task007/final/device/standard.txt)同一进程 AutoPlay、内置 Replay、无输入 Play 均从 0 开始，到 8.000 s 结束，依次为 4/0、3/1、0/4，400、300、0 分，Native 均为 Ok。

AC-001～005 分别复跑定位恢复、时钟边界、命令交错、组合故障和兼容矩阵，AC-006 主机、架构、实时路径、真机与性能回归通过。本轮未确认未解决 P0。S4 通过，S5 待用户明确签收，未发布。

## 产品验收

| 验收 | 计划证据 | 状态 |
|---|---|---|
| AC-001 | TEST-003 定位边界、故障资源及重载对照 | PASS |
| AC-002 | TEST-004 单调时刻、位置进展及 EOF 边界序列 | PASS |
| AC-003 | TEST-005 命令插入前后输入和判定对照 | PASS |
| AC-004 | TEST-006 生命周期、曲尾与组合故障 | PASS |
| AC-005 | TEST-007 故障脚本、旧新轨迹、Replay 矩阵 | PASS |
| AC-006 | TEST-008 主机、真机、实时路径与性能记录 | PASS |

执行后按[测试计划](test-plan.md)逐项追加日期、版本、环境、命令、预期条款、实际结果、差异、证据路径与哈希。保留首次失败和复测记录。缺必要环境时说明阻塞原因。签收与发布分别登记，以[规格元数据](spec.md)为准。
