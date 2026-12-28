# 采集入口与主机验证

## v0.1.2 运行轨迹

Harmony 使用 [v0.1.2-runtime](../specs/product/runtime-reliability/spec.md) §5.1。冷启动后在首次 initialize 之前开始采集，同一轮重载使用相同素材和模式。runtime 记录音频控制返回、平台结果、播放基准、进度检查及最外层状态。诊断界面显示首因和暂停失败，成功重载后清除。

主机测试 hrk_runtime_trace 在 build/host/runtime-traces-* 生成三种模式的合成轨迹。Play 和 AutoPlay 沿用下方 CLI。Replay 模式使用原始二进制文件，缺失或哈希不符将返回 TraceAssetMismatch。最小化目录包含 input.replay。例子使用测试生成的 Replay.jsonl 和被拒绝的事件 1。

```powershell
build/host/Debug/hrk_trace.exe replay --trace Replay.jsonl --chart tests/data/charts/simple_sequence.json --audio tests/data/audio/short_test.wav --replay tests/data/replay/mixed.replay --out result.json
build/host/Debug/hrk_trace.exe minimize --trace Replay.jsonl --chart tests/data/charts/simple_sequence.json --audio tests/data/audio/short_test.wav --replay tests/data/replay/mixed.replay --event 1 --out-dir minimal
```

## v0.1.1 历史采集与兼容测试

契约见 [输入可靠性规格](../specs/product/input-reliability/spec.md) §4，结果见 [validation](../specs/product/input-reliability/validation.md)。此入口覆盖 TASK-002 采集、TASK-003 原始调度 CLI 和 TASK-006 修复回归。

主机执行：

```powershell
cmake --build build/host --config Debug
ctest --test-dir build/host -C Debug --output-on-failure
```

`hrk_input_trace_tests` 由 Node 测试入口启动，生成合成 Chart/WAV、真实主机与源码/规格摘要，再运行 C++ 测试和独立导出检查。每次轨迹保存在新的 `build/host/input-trace-tests/run-*` 目录；它们是单元测试轨迹，不是本轮真人根因证据。输出末尾给出实际目录。大容量溢出文件留在 build，不作为设备轨迹使用。

`hrk_policy_test` 自动解压 TASK-004 归档的两轮设备轨迹到独立的 `policy-tests/run-*`，先核验旧策略结果，再对派生运行检查提交顺序、判定和逐帧触点。可用 `ctest --test-dir build/host -C Release -R hrk_policy_test -V` 查看摘要。原轨迹无需改写。v0.1.1 的 Harmony Play 使用 v0.1.1-reorder，新老轨迹均由 header 区分。

Harmony 调试调用顺序：

1. 在未 Playing/Paused 且 load 前准备 [InputCaptureMetadata](../src/app/harmony/entry/src/main/cpp/types/libhrk_entry/index.d.ts)。填入实际源码/规格版本、构建模式、设备/系统、Chart/WAV 的 SHA-256、来源类别及实测刷新率；未知刷新率填 null。原始素材必须与 initialize 使用的字节相同。
2. 调用 Native `beginCapture(metadata)`，确认返回 `Ok`，再使用原有 initialize/command 操作。采集默认关闭，不自动开始游戏。
3. 暂停或自然结束后调用 `endCapture()`。该调用不替代 pause/stop，也不隐式清空 pending；`CaptureBusy` 时保留状态并稍后重试。
4. 调用 `exportCapture(filesDir + '/新的运行名.jsonl')`。检查返回值；已有路径不覆盖，失败可用新的可写路径重试。不要在回调或帧处理路径导出。
5. 核对 summary 和 provenance。非完整采集不能用于排他性归因或完整复现；缩短采集时长后重采。接受事件 Replay 仍通过原 exportReplay 单独保存。

Native 接口已经编译验证；TASK-002 未运行本轮设备采集或性能测量。真实设备按 [DEVICE](DEVICE.md) 及功能 TEST-007/008 在后续任务验证。

## TASK-004 真机调试包

在仓库根目录运行 `python tools/harmony/build-input-capture.py --deveco "D:/ophm/DevEco Studio"`，根据本机调整路径。需要已为目标设备授权的本地签名配置和干净的产品源码。脚本在 build 下生成隔离工程，仅改该副本的页面和 CMake 引用，打印签名 HAP 路径和 SHA-256。自动注入须另建带 `--injected` 的包。禁止把自动输入计为真人。

按 [设备步骤](DEVICE.md) 安装生成的包并冷启动。确认标题来源，首次就绪后点“开始”。每轮只用 Play 模式，等待自然结束和“已保存”提示，记录运行名。v0.1.2 每轮冷启动后点开始。依次单指按音符、双指交错、双指连续滑动后分别松开。急需暂停导出时点暂停再点保存 Replay。每轮读取应用 files 下同名的 .jsonl、.replay、.json，分别对应原始轨迹、接受事件和判定结果。实际刷新率未知时保留 null。

用该构建的 `entry/src/main/resources/rawfile` 下的 simple_sequence.json 和 short_test.wav 执行下面的 CLI 和既有 hrk_headless。检查素材字节、完整性、事件对账及两条路径的判定与分数。不得用文件名相同但换行不同的谱面替代。

## 离线 CLI

主机构建生成 `build/host/Debug/hrk_trace.exe`（其他生成器按实际输出目录）。从仓库根目录执行以下命令，将占位路径替换为同一次采集的原始素材：

```powershell
build/host/Debug/hrk_trace.exe validate --trace trace.jsonl --out validation.json
build/host/Debug/hrk_trace.exe replay --trace trace.jsonl --chart chart.json --audio audio.wav --out result.json
build/host/Debug/hrk_trace.exe compare --expected expected.json --actual result.json --out diff.json
build/host/Debug/hrk_trace.exe minimize --trace trace.jsonl --chart chart.json --audio audio.wav --event 2 --out-dir minimal
```

输出必须使用新路径。minimize 保存 trace.jsonl、result.json、minimization.json 及原始素材；可直接对派生 trace 执行 replay。它保留源事件号和目标拒绝，记录实际删减过程。工具不会排序原始事件或代替 Session 决定接受/拒绝。退出码、失败 JSON 和完整性要求以 spec §4.8 为准。

`hrk_trace_cli` CTest 项生成合成轨迹，执行严格解析、所有 CLI 路径、五组单变量对照、结果重放一致性及最小化再重放。日志给出新的 `build/host/trace-cli-tests/run-*` 与 `cli-*` 目录。对照中的稳定事件时间顺序只是假定理想到达的合成输入，不代表设备上真实发生的操作。
