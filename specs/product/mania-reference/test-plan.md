# v0.1.4 测试计划

验收以[规格 §6](spec.md)为准。每例保留原始谱面、模块身份、设置、音频摘要、输入与控制顺序、每个边界的轨道持有、完整 JudgmentResult、Score、Replay 和诊断。期望由规则独立推导，不能以当前输出生成唯一预期。

| 测试编号 | 验收 | 计划方法 |
|---|---|---|
| PROD-MANIA-TEST-001 | 全部 | 评审时间单位、二进制布局、模块选择、控制顺序与状态转移表，逐项核对内核隔离和资源上限 |
| PROD-MANIA-TEST-002 | AC-001 | 用 4、5、8 轨和越界轨数，空谱、最大数量及超限、重复字段、未知类型、乱序、同轨交叠、100/101 ms 间隔、199/200 ms 长度、尾音不足及错模块加载核对身份与错误 |
| PROD-MANIA-TEST-003 | AC-002 | 覆盖 x=0、1、内部分界及相邻可表示浮点值。起点窗两端与外侧 1 ns，跨轨同刻和弦、FIFO 反序、空击、多次 DOWN、跳帧多对象超时，比较输出顺序 |
| PROD-MANIA-TEST-004 | AC-003 | 两轨并持，交换 MOVE 位置，非 owner 释放，尾窗两端与外侧 1 ns，提前 UP、CANCEL、无 UP、重复 DOWN、ID 复用、拒绝释放后再按。核对每次结算与持有清空 |
| PROD-MANIA-TEST-005 | AC-004 | 正负及零偏移交叉，首尾越界、暂停前已提交/暂存、后台后销毁 Surface、seek 到头前/头部/中间/尾部/同刻、EOF、ReplayFull、故障停止。对照 Play 分支与 Replay/AutoPlay 重建 |
| PROD-MANIA-TEST-006 | AC-005 | 人工输入与 AutoPlay 分别录制，按 30/60/90/120 Hz 调度各重复 100 次。覆盖同刻中断顺序、损坏长度、版本冲突、错谱、错规则、容量边界及旧 v1 文件。独立验证历史四策略与新原调度 |
| PROD-MANIA-TEST-007 | AC-001、006 | 两端加载同一谱面。真机双指并持、单独释放、另一指 Tap、缩放与重建，核对轨界、判定线、长条和节拍说明。区分真人、自动注入与主机模拟 |
| PROD-MANIA-TEST-008 | AC-004～006 | 双模块切换，回归 ReferenceGame、校准、提示、故障与历史数据，运行 Windows、Linux sanitizer、架构、实时路径和真机性能检查。记录峰值与改动理由 |

## S1 推导的补充用例

- TEST-005 在满额前最后一条 DOWN 起按成功，下一条同刻 UP 被拒。分别注入暂停成功和失败，按规格 §5.2 对比中断数、故障与水位。回退到 DOWN 前重试，确认槽位回收。
- TEST-006 构造同刻 DOWN → 中断 → 另一轨 DOWN，预期 116 字节。将中断移至首条、污染保留字节、截断或附加字节，均应拒绝。组合版本、身份、哈希错误核对优先级。另测无输入时已发生超时的中止前缀。
- TEST-007、008 用跨越整个画面的 Hold、窗口两端、密集八轨和最大提示压力核对裁剪及预算。

## S2 主机入口

[hrk_mania_tests](../../../tests/mania_tests.cpp) 覆盖 TEST-002～004，工作目录为仓库根目录。[CLI 对照](../../../tools/check-headless.mjs)分别核对默认回放与四轨 AutoPlay 的完整结果。通过 CTest 运行 hrk_mania_tests 和 hrk_headless_fixture。双端样例安排见[设计](design.md)。

## S3 集成入口

- [集成测试](../../../tests/mania_integration.cpp)执行 TEST-005、006 的主机部分及 TEST-007 的几何对照。两种录制分别以四种调度各运行 100 次。原调度使用合成时钟，独立断言提交水位、控制顺序与清理。
- [命令行对照](../../../tests/check-mania.mjs)在独立临时目录调用 hrk_trace、hrk_headless 和 timing.mjs。核对中途前缀与完局差异，并拒绝被改动的中断时刻或模块哈希。
- [设备操作步骤](../../../tests/DEVICE.md)供 S4 使用。标准和采集包需分别核对包内谱面和音频字节。构建结果不替代真机验收。

## S4 执行入口

见[设备步骤](../../../tests/DEVICE.md)与[实测记录](validation.md)。对设备文件使用 `hrk_replay_matrix chart.json audio.wav session.replay session-result.json mania`。ReferenceGame 省略最后一个参数。Mania 对照以记录水位为界，核对提交总数及每条判定，停止样本每次重放后先结束测试局。注入轨迹按 runId 配对，执行 `python tools/check-device-traces.py <轨迹.jsonl> --jobs 6`。核对截断后的输入和中断字节、成绩、逐操作状态和时序。未触发 seek 时也须验证顺序。

## 关键对照样例

使用规格 §2 的两对象示例。以下均为预期推演，时间为校准后的歌曲毫秒，先处理轨 0 再处理轨 2。

| 输入或控制 | 应观察的差异 |
|---|---|
| 两指 1000 按下，持有者 1950 释放 | 先 Tap 后 Hold 两个 PERFECT，尾误差 −50 ms |
| 持有者在 1950 前 1 ns 释放 | Tap PERFECT，Hold MISS，持有立即清空 |
| 另一指在 2000 释放，持有者不释放 | 无权释放不触发判定，尾窗结束后 1 ns 才 MISS |
| Play 冻结水位 1500 时成功暂停，恢复后 2000 释放 | 在 1500 中断结算，后续释放不重复计分。回放须保留该差异 |
| 无中断的完整成功 Replay 在播放中手动暂停后恢复 | 暂停不增加录制中断，仍可按原事件成功释放 |

执行入口参照[系统测试策略](../../../TEST_PLAN.md)、[设备说明](../../../tests/DEVICE.md)与[校准基线](../timing-calibration/test-plan.md)。缺必要设备时记录 BLOCKED。不得从软件绘制时刻推断物理音画同步。
