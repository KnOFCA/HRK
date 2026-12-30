# Harmony 设备验收执行步骤

## v0.2.0 Arc

1. 普通包按停止、切换至 Mania、停止、切换至 Arc 进入练习。记录 XComponent 实际边界与校准。AutoPlay 双指阶段暂停，截图后重建画面并调整尺寸，核对十字与判定平面，然后恢复、检查逐项结算、保存、回放、经 Gesture 切回 Reference。
2. 隔离采集包见[测试计划](../specs/product/arc-reference/test-plan.md)。真人与注入各自冷启动，保留同名 jsonl、json、replay。展示日志前询问持有路径、区分两指的方法及一次终态原因。不得用注入替代真人。
3. 交叉注入使用实时布局中 XComponent 的宽高换算起点和终点。时间以 Session 接受值为准，保留未命中样例。核对原调度与四档回放。
4. 分模块运行 60 秒性能包，核对 activeMode、帧桶、p95 和采集完整性。切换包前取回文件，结束恢复普通包。

## v0.1.4fix 判定反馈

1. 普通包停止后切至 Mania，确认「判定反馈 · 开」。先运行 AutoPlay 检查双轨金色框、第二轨短按、双释放和末次点击，结束逐项翻页。保存 Replay 后回放，对照每项时间和原因。点击「再练一次」应开始真人 Play，确认不会遗留演示计分。
2. 执行[真人对照](../specs/product/mania-feedback/test-plan.md)。仅在就绪或结束时切换，切换会装载下一局 Play。每局结束先记录玩家原话及各页结果、保存 Replay 并依照下节取回文件，再开始另一局。触摸提示和校准保持一致。若未出现实际持有，另开一局补测。
3. 沿用下节双模块流程。性能包的 --baseline off 表示关闭轨迹采集。Mania 默认开启判定反馈，再加 --no-feedback 生成关闭组。分别在 60 和 120 Hz 请求下核验实际 activeMode、帧桶、p95、判定和录制字节。结束后恢复普通包。

## v0.1.4 Mania 双模块对照

以下是 S4 操作步骤，判据见[规格 §4～6](../specs/product/mania-reference/spec.md)，拍点见[样例表](../specs/product/mania-reference/design.md)。

1. 分别登记标准包和采集包的摘要、设备、刷新率、校准设置与输入来源。冷启动标准包默认 ReferenceGame。点「停止」后点「切换至 Mania」，确认四轨与拍点说明。已加载、播放、暂停及试校期间验证禁止切换。
2. AutoPlay → 开始，核对四次判定。Play → 开始，听两拍后同时按住第 1、3 轨，下一拍点第 2 轨，再下一拍放开两指，最后点第 4 轨。另开一局提前松开一指，核对另一指仍可独立命中。重复跨轨滑动、调整尺寸与画面重建。
3. 分局在持有中暂停、退后台、定位、停止。记录中断时刻和结果。保存 Replay 后先取回 files/session.replay 与 files/session-result.json，再做下一次保存。Replay → 开始，核对最终保留分支。未结束样本只比对提交数与水位以内的判定。停止后切回 ReferenceGame，执行旧版固定回放对照。
4. 采集包用 `python tools/harmony/build-input-capture.py --deveco <IDE目录> --mania` 构建，自动注入另加 `--injected`。每局冷启动，取回同一 runId 的 JSONL、Replay 与结果。使用 hrk_trace replay 并指定原始 JSON、WAV 和新输出路径。分别登记真人与自动注入结果。

5. Mania 长按控制探针在上述注入包命令后加 `--hold-controls`。按开始后约 1 秒注入两指跨轨移动。隔离页面在 1.4 秒调用暂停、定位至 1.15 秒和恢复，避免第二个注入器点击先触发 CANCEL。以实际 DOWN 时间和控制水位确认是否覆盖持有。另测普通包前后台、手动暂停和停止。
6. Mania 性能使用 `--mania --baseline off --hz 60` 及 `--mania --baseline off --hz 120`。仅隔离包替换为 64 秒音频与八轨混合谱，保留工程中的四轨示例。等待自动保存，取回同名前缀的 .metrics.json、.json 和 .replay，保留隔离目录中的 mania_performance.json。四次记录 activeMode，再与帧桶及帧间隔对照。校验时将采集文件置于同一目录，向 check-device-traces.py 传入完整 JSONL 路径。

## ReferenceGame 基线

预期与门禁引用 [验收契约](../specs/product/rhythm-kernel/acceptance.md)。任何步骤未实测不得记 PASS。HDC 安装即使进程返回 0，也必须检查其输出中的安装结果。

1. 构建签名 HAP，记录 SHA-256；连接设备，记录型号、系统与刷新率。安装 `entry-default-signed.hap`，启动 `com.hrk.reference / EntryAbility`。
2. 确认页面、Native Surface、清屏与移动音符；AutoPlay → 开始，观察音频、SongTime、PERFECT=4 / MISS=0 和 Score=400。
3. Replay → 开始，等待结束，确认 fixed mixed 的完整结果；保存 Replay 并回传 files/session-result.json，与 tests/expected/mixed_result.json 对比。
4. Play → 开始，在音符到达横线时触摸。验证 DOWN / MOVE / UP、多指及退出触摸的行为；记录实际触摸，不能用自动输入代替。保存 Replay，回传并用 hrk_headless 重放，比较完整结果 JSON。
5. 运行到 5 秒暂停，等待 2 秒后观察冻结，恢复 1 秒后确认约 6 秒；seek 50% 后确认位置与重建状态。切后台再回前台，确认保持 Paused；旋转或销毁/重建 Surface，确认安全释放与恢复。
6. 点击“60s 基线”，使用 64 秒音频与持续音符运行 AutoPlay；资源准备 3 秒后开始播放和采样，至少 67 秒后点击保存，回传 frame-metrics.json 检查 complete=true、帧间隔 p95 和最低每秒 FPS；支持时请求 120 Hz 并记录实际结果。不以瞬时 HUD FPS 代替完整采样。
7. 对剩余设备相关 TC 逐条记录实际操作、输入和结果，保留独立设备证据。主机 stress 测试不替代真机稳定性。

可用命令（从仓库根目录运行；hdc 必须在 PATH 或使用 SDK 完整路径）：

```powershell
hdc list targets
hdc install src/app/harmony/entry/build/default/outputs/default/entry-default-signed.hap
hdc shell aa start -b com.hrk.reference -a EntryAbility
hdc file recv -b com.hrk.reference /data/storage/el2/base/haps/entry/files/session.replay build/device/session.replay
hdc file recv -b com.hrk.reference /data/storage/el2/base/haps/entry/files/session-result.json build/device/session-result.json
build/host/Debug/hrk_headless.exe tests/data/charts/simple_sequence.json tests/data/audio/short_test.wav build/device/session.replay
```

资源加载失败不进入 Playing；Backend 错误应显示可追溯错误。无签名、设备断开、接口不可用均记录 BLOCKED，不放宽 Release Gate。

自动化平台输入与生命周期：`python tools/test-device-input.py --hdc <hdc路径>`、`python tools/test-device-lifecycle.py --hdc <hdc路径>`。平台注入不替代真实手指与听感确认。模拟器性能测量期间暂停主机构建、全盘搜索等负载；保留失败探测与最终独立运行两类结果。

## v0.1.2 TASK-007

在仓库根目录使用 Release 版 hrk_trace、hrk_replay_matrix 和 hrk_headless。以下命令中 $hd 为 SDK 的 hdc.exe，$ide 为 DevEco Studio 目录。按实际安装成功信息核对签名包。采集每轮从进程冷启动开始，勿复用已结束的会话。

1. 用 `python tools/harmony/build-input-capture.py --deveco $ide --injected` 构建测试包。依次用 `python tools/test-device-reliability.py --hdc $hd --scenario life`、switch、rate 和 cancel 验证生命周期、双指滑动中切换刷新率、先请求高刷新率再滑动、按住切后台。switch 单独加 --switch-during-touch 构建。测试页面在 start 返回后 1300 ms 调用原 120 Hz 命令，避免另一路系统点击取消当前手势。分别保存日志、同名 .jsonl、.replay 和 .json，用 `python tools/check-device-traces.py --jobs 4 <轨迹路径...>` 核验。检查 switch 时 request_120hz 的 hostTime 落在实际收到的 DOWN 与释放之间，检查系统 activeMode。仅点击按钮不足以证明切换成功。
2. 用 `python tools/harmony/build-input-capture.py --deveco $ide --baseline on --hz 60` 生成基线。对 on/off 各测 60、120、30、90。60 沿用默认值，120 使用产品请求，30/90 仅在隔离工程中替换请求范围，轨迹沿用 request_120hz 操作名，目标以 runId 为准。不得把请求值填成实测值。
3. 启动后等待自动播放结束，在运行中第 7、22、37、54 秒用 `& $hd shell hidumper -s RenderService -a screen` 记录 activeMode。每轮保存包含安装结果、运行名及采样行的 run-on-60.log 等日志和同名基线 .metrics.json、.json、.replay 及开启时的 .jsonl。执行 `python tools/check-runtime-device.py <目录> --gate`。核对 60 个桶、测前时间戳提前量、开启时的健康轨迹、判定和 Replay。听感由现场人员另行确认。
4. 换回普通签名包，同一进程依次加载 AutoPlay、内置 mixed Replay 和 Play。核对每次就绪归零、结束时间和得分。自动注入与手指输入分开登记。

## v0.1.3 TASK-007

先完成 Windows 和 Linux sanitizer 回归。使用同一实现、设备、谱面、PCM 和默认音量。以下命令使用前文的 $hd 与 $ide。每轮确认安装成功并冷启动，仅操作 HRK 应用。保存测试包哈希与源输入摘要。测试结束恢复普通签名包。

1. 运行 `python tools/harmony/build-input-capture.py --deveco $ide --timing`。真人听 4 拍、跟拍 16 次，记录有效、重复、漏拍、窗外、建议值与 MAD。现场确认听感、输出设备。采纳建议或手动设置后打开提示，确认、开始、点按至保存。保留页面读数和实际生效的轨迹快照，两者分开记录。
2. 加 --injected 构建自动测试包。在校准页执行 `python tools/test-timing-device.py --hdc $hd --output build/s4/device --preview --bias positive`。分别测 positive、negative、zero，再测零配置关闭提示。普通包执行同一命令加 --standard，零配置对照开关，关闭提示一轮加 --controls 检查试校中断、重置和取消。核对关闭采集时的 Replay 和设备结果，帧统计仅在完整测量窗口内用于性能验收。
3. 同一自动包用 --configure-only --preview 完成设置，随后按 v0.1.2 流程分别执行 life、rate、cancel、switch。最后一项需在构建时加 --switch-during-touch。收回每轮同名 jsonl、json 与 replay。保留真实 activeMode，区分静态与触摸时的结果。
4. 基线按 v0.1.2 流程测 8 轮，打包增加 --timing。用 `python tools/check-runtime-device.py build/s4/device --gate` 验证运行时、触摸中切换和性能。用 `python tools/check-device-traces.py <Play轨迹...>` 校验 Replay 字节、判定及 100 次原调度重现。以 `python tools/check-timing-device.py <timing轨迹...>` 独立复算分段和统计分母，检查无交换失败的 Play 轨迹中逐事件首次提示、开关对照和真实提前次数。任一轨迹不完整时不作为通过依据。
5. 普通包按同进程 AutoPlay、Replay、Play 轮换复核加载与结果。记录版本、场景、时钟域与未测项。未证明原始触摸时钟和接收时钟同域时按 unknownClock 处理。成功提交时刻不代表物理显示时刻。

## v0.1.1 TASK-007

在仓库根目录设置 PowerShell 变量 `$hd` 为 SDK hdc.exe 路径，`$ide` 为 DevEco Studio 目录。先用 Release 主机构建生成 hrk_trace、hrk_headless 和 hrk_replay_matrix。测试包单独生成到 build，脚本打印签名包路径、包 SHA-256 和工作区摘要。每次安装确认成功，再启动 EntryAbility。

1. `python tools/harmony/build-input-capture.py --deveco $ide` 生成真人包。首次点开始，其余轮次先点 Play 再开始。依次单指、双指交替释放、双指快速滑动到 EOF。每轮确认已保存，分别保留操作人确认和原始输入统计。
2. 同一打包命令加 `--injected`。用 `python tools/test-device-reliability.py --hdc $hd --scenario life` 执行生命周期操作。rate 请求高刷新率并注入双指滑动。cancel 在按住时切后台。要触发竞争手势，可另构建 `--injected --cancel-gesture` 包并执行 gesture。仅实际采集到的 CANCEL 计入覆盖。
3. 另构建 `--baseline on`、`--baseline off`，分别配合 `--hz 60` 和 `--hz 120`。启动后自动准备 3 秒、播放并导出。运行中多次用 `& $hd shell hidumper -s RenderService -a screen` 保存 activeMode，对照 metrics 文件中的实际帧数、60 个桶、p95 和最大间隔。保留未达到目标刷新的结果。AutoPlay 基线只用于性能，不能作为 Play 原始输入夹具。
4. 用 `& $hd file recv -b com.hrk.reference /data/storage/el2/base/haps/entry/files build/device` 收回文件。按 runId 选取 Play 文件，运行 `python tools/check-device-traces.py <trace.jsonl> ...`。同名 .replay 和 .json 必须在相同目录。逐轮保存 .verified.json，再核查阶段、残余拒绝、清理和 EOF pending。设备脚本不会自动确认人工操作。

## v0.3.0 Gesture

1. 普通包依次停止并切换到 Mania、Arc、Gesture。记录校准、设备方向和 XComponent 实际尺寸。先用 AutoPlay 确认双轨交叉、左/右/上/下箭头和两个滑过环，结算应为 8 PERFECT、800 分。暂停、调整视口、恢复，再检查保存和 Replay。
2. 真人 Play 在 1～2 秒跟随滑条。单独练习第一轨，在交叉附近先按新指再松旧指，左右手分别接管。另录双轨不换手。收集方向、接管手及一个终态的原始回答后再查看记录。无有效换手需补采。
3. 在 tools/harmony/build-input-capture.py 中选择 --gesture。真人不加注入参数，注入用 --injected，性能包用 --baseline on 或 off。按既有流程保存同名 jsonl、json、replay、视口与实际刷新率证据。真机采集与主机合成分开报告。
