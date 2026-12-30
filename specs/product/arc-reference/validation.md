# v0.2.0 验证记录

## S1 技术评审

2026-12-29，Codex，Windows，基线 `bea7b3e` 加工作区。用户要求“按项目驱动分阶段完成v0.2.0迭代，每阶段后等待”。TEST-001 静态评审完成，规格 v2 为 Reviewed，审批 Pending。未实施、构建或运行产品测试。

| 核对依据 | 结论 |
|---|---|
| src/kernel/base/base.h、src/kernel/gameplay/session.cpp | 时间与事件预算见设计 §4。音频覆盖不足沿用 InvalidArgument。中断模拟可复用 |
| src/interface/game/game.h、tests/mania_tests.cpp | 复用持续状态与反馈入口，另测检查点同刻释放及跟踪失败原因 |
| src/interface/render/render.h、tools/input-trace/trace.h | 缺少深度批次，原策略限定 Mania。新增能力和独立策略留给 S3 |
| tests/DEVICE.md、前版签收记录 | 实际刷新率、真人辨识和自动注入分开记录，无本版设备结论 |

文档检查使用 Git Bash 执行 `tools/sdd/check.sh`。首次 FAIL=3、BLOCKED=0，规格 §6 的导航链接与门禁同段，触发 C2 反向依赖检查。分离导航后复测退出码 0，FAIL=0、BLOCKED=0。`git diff --check` 无输出。上述结果只覆盖文档治理。

## S2 主机验证

2026-12-29，用户明确回复“批准 S1，进入 S2，完成后等待”。Codex 在 Windows、VS 2022、CMake 3.27.3 上以 bea7b3e 加工作区执行。[证据清单](../../../evidence/PROD-ARC/2026-12-29-s2/manifest.json)记录命令、版本和 SHA-256。上文 Pending 为历史状态。

| 主机范围 | 预期与实际 | 结果 |
|---|---|---|
| TEST-002 | 验证原始 ID、哈希、时间、相切拒绝及容量边界。8 MiB、10000 条、200000 点、1000000 自动输入预算的合法与超限样例按预期处理 | PASS |
| TEST-003 | 正反半值、圆周、检查点前后 1 ns、同刻 FIFO、首尾窗、长帧与静止保持符合预期 | PASS |
| TEST-004 | 交叉换位后两条均在 1250 ms 检查失败，单指取消不影响另一指，复用 ID 可再次命中 | PASS |
| TEST-005 主机部分 | Play 暂停与回退重建、Replay 和 AutoPlay 暂停定位、stop、空持有中断及超量中断拒绝符合预期 | PASS |
| 调度对照 | 每个构建对双轨命中和中断分支分别以 30/60/90/120 Hz 各回放 100 次，判定序列、原因及分数一致。两种构建的 CLI 均为 2 PERFECT、0 MISS、200 分 | PASS |
| 全量 CTest | Debug、Release 各 15/15，含旧模块、架构、诊断与故障回归 | PASS |

首次生成时目标引用的测试源文件尚未写入，补齐后重新配置成功。首次尾窗测试混用了手动 ID 0 与自动 ID 1，统一持有者后通过，保留独立错指断言。未运行 Harmony、Arc 原调度工具、设备性能与真人验证。下表为 S4 整体验收状态。

## S3 双端集成

2026-12-29 用户要求“进入 S3，完成后等待”。Codex 在 Windows、VS 2022、CMake 3.27.3 和 DevEco Studio 上执行。基线 bea7b3e 加工作区。[清单](../../../evidence/PROD-ARC/2026-12-29-s3/manifest.json)记录命令、代码与产物哈希。S2 的渲染及采集限制为历史状态。

| 项目 | 预期与实际 | 结果 |
|---|---|---|
| TEST-002、005 | Headless 使用 Harmony 练习资源得到 3 PERFECT、300 分。密集样例 38 PERFECT、3800 分。定位后恢复几何且提交失败未修改已录输入 | PASS 主机 |
| TEST-006 | 四角、中心、宽高比、静止、长段裁剪、交叉、无效批次与恢复通过。5000 ms 时两条轨迹截面中心均为 (0.5,0.5)，共 12 顶点，见[几何摘要](../../../evidence/PROD-ARC/2026-12-29-s3/scene.json) | PASS 主机 |
| TEST-007 | −30、0、+30 ms 的合成输入均重现 Interrupted，错误策略、键、身份及哈希拒绝。零偏移样例另做 100 次原调度和四档各 100 次 Replay，1560 ms 截止时 1 MISS、2 条记录 | PASS 主机 |
| 回归与构建 | Debug、Release 分别 15/15。Harmony 原生库、普通签名 HAP、注入采集包和性能采集包构建成功 | PASS |
| 实机 | 两次 hdc list targets 均为 [Empty]。未安装或运行 HAP，GLES 运行、真实触摸、尺寸变化、Surface 重建、真人辨识和性能待 S4 | BLOCKED |

[合成样例](../../../evidence/PROD-ARC/2026-12-29-s3/test.jsonl)由脚本时钟与主机 Session 生成。test.json 是依据单指起按和暂停边界手写的期望值，非设备导出。可用 Python 运行 tools/check-device-traces.py 并传入该样例复核。[报告](../../../evidence/PROD-ARC/2026-12-29-s3/test.verified.json)与实际设备证据分开。

首次主机构建出现 C4459 局部变量遮蔽，改名后通过。检查发现性能包的 Surface 就绪回调可能选择普通模式，改为性能 AutoPlay 并重新打包。重打包时 PowerShell 展开单参数导致命令拒绝，直接传入参数复测成功。S3 结束时尚未执行 S4、S5。

## S4 验收执行

2026-12-29，用户要求“进入 S4，完成后等待”。Codex 在 bea7b3e 加工作区执行。见[证据清单](../../../evidence/PROD-ARC/2026-12-29-s4/manifest.json)。清单区分首测包和显示修正包，记录实际源文件摘要及产物 SHA-256。设备为 DAL-W20、OpenHarmony-7.0.0.130、3036×1952，触摸和视觉偏移均为 0 ms，预览关闭。测试包通过 hdc install -r 安装，未清除应用数据。下列数据不代表物理显示延迟。

### 主机与工具

- Windows VS 2022，分别执行 cmake --build build/host --config Debug 或 Release --parallel 6，然后 ctest --test-dir build/host -C 对应配置 -j4 --output-on-failure。修正后 [Debug](../../../evidence/PROD-ARC/2026-12-29-s4/retest-Debug-tests.log)、[Release](../../../evidence/PROD-ARC/2026-12-29-s4/retest-Release-tests.log) 各 15/15。新增 Arc 双指 2000 次 MOVE、提交绘制、暂停、回退、恢复到 EOF 后 new 计数不增加。补测百万输入边界、ReplayFull 及暂停失败不补判。收拢提示有独立位置断言。
- WSL Ubuntu、Clang 14、Node 22。首次 PATH 带括号导致启动失败，改用显式 Linux 路径。Clang 警告旧类型断言中的 dynamic_cast 未执行，改用 declval 保留 const 检查。默认链接的[首轮](../../../evidence/PROD-ARC/2026-12-29-s4/linux-first.log)有 4 项失败，子进程出现 SIGSEGV，无 sanitizer 堆栈。保留 ASan、UBSan 及泄漏检测，改用非 PIE 可执行文件，两次完整复跑均通过。未确定默认链接失败的根因。[最终日志](../../../evidence/PROD-ARC/2026-12-29-s4/linux-retest.log)。
- 复现 Linux：使用 Ninja，配置 -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_COMPILER=clang++ -DHRK_SANITIZE=ON -DCMAKE_EXE_LINKER_FLAGS=-no-pie。设置 ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 和 UBSAN_OPTIONS=halt_on_error=1，构建后执行 ctest --output-on-failure -j4。

### 真人与注入

首局真人原话“未看到判定线，且画面比例过于细长”。[原调度对照](../../../evidence/PROD-ARC/2026-12-29-s4/human-1798545869330.verified.json)有 242 条接受输入，单指按下约 1765 ms，双指按下约 4140、4161 ms。三个位置在起点圆内，但均已超过起按窗，发生三次 StartTimeout。没有实际持有，无法据此确认双指辨识。初版视口 2954×596。按[设计 §7](design.md)修正到 1248×780，增加提前定位、固定短线与收拢框。未调整输入时序和分数。

| 来源和 runId | 起按和终态 | 对照 |
|---|---|---|
| human-1798545869330 | 首局真人，3 MISS | 一致 |
| injected-1798545676102、injected-1798545732657 | 全宽与缩放，约 3784、3898 ms 起按，未进入双轨起窗 | 一致 |
| injected-1798545765825 | 跳过首条，双指约 3997 ms 起按，6001、6003 ms 松开，两条命中，200 分 | [一致](../../../evidence/PROD-ARC/2026-12-29-s4/injected-1798545765825.verified.json) |
| injected-1798546195175 | 修正后缩放，约 3944、3945 ms 起按，稍早于窗口，3 MISS | [一致](../../../evidence/PROD-ARC/2026-12-29-s4/injected-1798546195175.verified.json) |

以上各局使用 tools/check-device-traces.py 对同名文件执行录制字节核对、原调度 100 次、四档各 100 次，逐项核对判定、原因及分数。解压同一前缀的 jsonl.gz 和 replay.gz，与同名 json 放在一起即可复测。注入仅代表自动输入。

### 场景与资源

普通签名包进入 Reference → Mania → Arc。AutoPlay 双指期间暂停、重建、缩放、恢复，逐项检查结算后保存回放，重放并切回 Reference。修正前后均为 3 PERFECT、300 分，录制 SHA-256 相同。修正后在 4.490 s 对照[暂停](../../../evidence/PROD-ARC/2026-12-29-s4/fixed-paused.jpeg)、[重建](../../../evidence/PROD-ARC/2026-12-29-s4/fixed-rebuilt.jpeg)和[缩放](../../../evidence/PROD-ARC/2026-12-29-s4/fixed-resized.jpeg)。按布局边界和谱面时间推算目标位置，在白色十字两臂取亮像素中心，六个位置的[测量值](../../../evidence/PROD-ARC/2026-12-29-s4/fixed-projection.json)与预期单轴差均小于 1 px。真机样本不覆盖所有角点及旋转，四角与交叉精确时刻为主机对照。

| 场景 | 请求 / 实际 Hz | 最低 FPS | p95 ms | 命中 |
|---|---|---|---|---|
| Reference 关闭采集 | 60 / 60 | 59 | 16.6354 | 124 |
| Mania 关闭采集 | 60 / 60 | 59 | 16.6304 | 1008 |
| Arc 初版开启采集 | 60 / 60 | 59 | 16.6301 | 38 |
| Arc 初版关闭采集 | 120 / 60 | 59 | 16.6376 | 38 |
| Arc 修正版开启采集 | 60 / 60 | 59 | 16.6381 | 38 |

通过 tools/harmony/build-input-capture.py 的 --baseline 参数构建，分别记录 4 次 activeMode。各组采样完整。修正版[峰值与帧桶](../../../evidence/PROD-ARC/2026-12-29-s4/dense-summary.json)显示最大帧间隔 22.2758 ms。密集谱三次录制逐字节一致，原调度复算及四档回放通过。501 ms 跨窗样例实测 492 顶点，固定缓存上限 1024。hidumper --mem 两次抽样中较大 PSS 为 139322 kB，非全程峰值。设备未切到 120 Hz，未证明持续 120 FPS。

### 迁移与接口

| 能力 | 结论与路径 |
|---|---|
| 连续输入、校准、中断、Replay v2 | 可复用 Session 和录制格式，原调度工具需显式绑定策略与身份 |
| 投影与资源 | 通用扩展 IRenderContext 的可选三角形提交和区间旁表、IGameRenderer::scene 只读规则状态、GameplaySession::render 错误返回。GLES 和 Headless 分别提交及记录 |
| 轨迹规则与反馈 | src/games/arc 独有的整数插值、离散检查、双指归属和起点提示。两次检查之间的短时离轨可能不可见 |
| 外部迁移 | 第三方谱面、资源、换手和分叉均未验证。Mania 旧版阻塞独立保留 |

### 2026-12-30 第二轮真人复测

用户反馈“已完成一轮游玩。能看清音符的移动和判定条件”。这确认了修正后的可读性有改善。按本轮指令，先从 DAL-W20 取回 human-1798595529678 的三个文件，再恢复普通签名包。普通包冷启动回到 ReferenceGame，Native: Ok。

- [轨迹](../../../evidence/PROD-ARC/2026-12-29-s4/human-1798595529678.jsonl.gz)、[录制](../../../evidence/PROD-ARC/2026-12-29-s4/human-1798595529678.replay.gz)、[设备结算](../../../evidence/PROD-ARC/2026-12-29-s4/human-1798595529678.json)来自同一局。源摘要与修正版 human2 一致，规格摘要对应[采集时的规格快照](../../../evidence/PROD-ARC/2026-12-29-s4/capture-spec.md.gz)。清单沿用 12 月 29 日启动的 S4 目录。
- 执行 `python tools/check-device-traces.py --jobs 6 build/arc-s4/human-1798595529678.jsonl`，退出码 0。原调度复算 100 次，30、60、90、120 Hz 各回放 100 次。[验证报告](../../../evidence/PROD-ARC/2026-12-29-s4/human-1798595529678.verified.json)记录 3 次 DOWN、904 次 MOVE、3 次 UP，全部接受，峰值两指，无丢弃、迟到、待处理输入或失败帧。截止 8000 ms，0 PERFECT、3 MISS、0 分。回放判定顺序、终态原因、分数及录制字节与设备一致。

| 对象（按结算顺序） | 正式输入与判定复核 | 结果 |
|---|---|---|
| 1 单指 | 1428.442 ms 按下，早于 1450 ms 窗口下界约 21.56 ms。后续 MOVE 不触发起按 | StartTimeout |
| 3 右下向左上 | 3970.092 ms 绑定指针 1。4150 ms 检查取 4145.315 ms 的位置 (7567,6947)，距目标 (7125,6275) 约 804.33，超过半径 800 | TrackingLost |
| 2 左下向右上 | 3963.464 ms 绑定指针 0，跨过交叉点并通过最后检查。6311.121 ms 才松开，比 6050 ms 上界晚约 261.12 ms | EndTimeout |

以上是程序按正式输入复核的结果。玩家辨识只依据展示日志前的自述评定，不以分数或程序推断代替。

参与者在看到第二局日志前补充“跟踪了左下开始的路径，根据颜色区分路径。失误出现在未及时点击路径”。其中路径与对象 2 实际持有相符。起按时机的解释与对象 1 未在窗口内按下相符，实测方向为偏早。参与者没有指定失误对象或早晚方向，不能将此自述归为对象 2 的松手原因。结合实测持有、投影、重建及复测反馈，AC-004 通过。

## 产品验收

2026-12-30，S4 验收 PASS。S4 完成时尚未签收，后续授权见 S5。默认 PIE 链接异常、实际 120 Hz 和未覆盖的实机显示组合仍按上述限制保留。

| 验收项 | 核对范围 | 状态 |
|---|---|---|
| AC-001 | 模块切换、主机谱面校验与双端身份 | PASS |
| AC-002 | 整数插值、检查点和跨调度对照 | PASS |
| AC-003 | 双指归属、取消、中断与终态序列 | PASS |
| AC-004 | 投影误差、触摸对齐、资源恢复、真人辨识 | PASS |
| AC-005 | 原调度、校准、控制、录制与各版本兼容 | PASS |
| AC-006 | 三模块回归、性能、架构改动和迁移差距 | PASS |

签收及发布以[规格元数据](spec.md)和真实证据为准。

[前版 S5 阶段签收](../../../docs/acceptance/v0.1.4fix.md)保留反馈可读性问题，原 AC-006 和整体验收仍为 BLOCKED，未发布。前版记录不计作本轮验收。

## S5 签收归档

2026-12-30，当前会话用户明确回复“批准 S4 验收，进入 S5 签收归档，完成后等待”。据此签收 PROD-ARC 需求版本 2 和 AC-001～006 的验收结果。TASK-001～008 完成，状态为 Approved / Approved / Complete / PASS / Accepted。未发布。

- 实现、S4 规格、设计与验证器基线为 `b0a9ef9a567b1236218b9306611ab120bf91ffe3`，由本地验证标签 `refs/tags/validation/PROD-ARC/2026-12-30` 固定。S5 只更新签收材料，未改行为和验收条件。
- [签收清单](../../../evidence/PROD-ARC/2026-12-30-task008/manifest.json)和[校验值](../../../evidence/PROD-ARC/2026-12-30-task008/SHA256SUMS)关联 S2～S4 原始记录。按 S4 方法复算 79 个构建输入和 84 项哈希，均匹配。Git 与工作区间的纯换行差异单列。普通签名包在本地核验，未入库。
- [基线 SDD 检查](../../../evidence/PROD-ARC/2026-12-30-task008/sdd.txt)通过。签收保留实际 120 Hz、物理显示延迟、实机旋转覆盖、默认 PIE 异常及外部兼容性限制。v0.1.4fix AC-006 仍独立阻塞。
