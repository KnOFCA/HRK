# 产品测试

`hrk_tests.cpp` 使用固定夹具，逐条输出 TC 或回归用例编号与 PASS / FAIL，失败返回非零退出码。没有使用 assert 宏，因此 Release 构建仍执行检查。

CMake/CTest 同时运行产品测试和 `tools/check-architecture.mjs`。输入队列测试包括 100000 次双线程传输；确定性测试比较完整 JudgmentResult 序列。Windows 内存测试记录进程 PrivateUsage；CI sanitizer 检查为独立补充，不能将尚未运行的 CI 当作当前证据。

`data/` 保存 Chart、Replay 和 PCM16 WAV 固定输入；`expected/mixed_result.json` 保存固定端到端结果。
设备测试步骤见 [DEVICE](DEVICE.md)，预期唯一来源见 [验收契约](../specs/product/rhythm-kernel/acceptance.md)。

## v0.1.2 故障注入对照

完成主机全量构建后，运行 `ctest --test-dir build/host -C Debug -R "hrk_runtime_trace|hrk_replay_matrix" -V` 检查三模式轨迹和四档 Replay 矩阵。参数与采集约束见[轨迹说明](INPUT_TRACE.md)。

用 Visual Studio 多配置生成器执行以下命令。Release 同样适用。直接运行 build/host/Debug/hrk_runtime_faults.exe 可查看每组对照。

```powershell
cmake -S . -B build/host
cmake --build build/host --config Debug --target hrk_runtime_faults
ctest --test-dir build/host -C Debug -R '^hrk_runtime_faults$' --output-on-failure
```

[脚本](runtime_faults.cpp)用[测试替身](../src/platform/headless/scripted_audio.h)推进虚拟 host 和音频帧。failNext 指定一次控制故障，frame 分别设置位置与采样对，缺失值用 std::nullopt。calls 统计阶段观测（包含状态查询和显式清理，排除 duration）。firstCallDiff 从 1 开始比较同组对照，gameDiff 比较完整判定、分数和序列化 Replay。live/running 是显式清理前的模拟资源状态。S2 记录的旧行为见[原始对照](../evidence/PROD-RUNTIME-RELIABILITY/2026-12-27-task002/baseline.txt)。TASK-003 增加三状态定位、恢复、Replay/AutoPlay 与旧策略对照。配合 hrk_input_trace_tests 检查 epoch、活跃触点、队列及水位。后续修复逐项改用[预期矩阵](../specs/product/runtime-reliability/test-plan.md)，保留本轮原始对照。

TASK-004 在同一目标的 clockMatrix 中使用虚拟单调时钟，覆盖三模式、三种采样条件与阈值两侧及等值，另测进度重置、长帧、暂停、定位、曲尾计数及暂停失败。脚本逐次推进虚拟 host，无需实际等待。

TASK-005 的 [输入轨迹测试](input_trace_tests.cpp) 使用与 Harmony 共用的 [runControl](../src/app/runtime_control.h)，覆盖平台、Session、重排暂存三个阶段的命令插入、清理与嵌套暂停结果。hrk_runtime_faults 同时检查音频信号合并、Surface 释放动作、启动重试和首因。运行两项目标可用 `ctest --test-dir build/host -C Debug -R "^hrk_(runtime_faults|input_trace_tests)$" -V`。平台动作由主机替身执行。
