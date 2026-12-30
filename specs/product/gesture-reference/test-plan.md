# v0.3.0 测试计划（S3 双端接入）

通过条件见[规格 §5](spec.md)。每例保留谱面和音频摘要、模块身份、校准、指针、正式输入和控制序号、水位、匹配候选、归属变化、终态原因和分数。分别记录真人、自动注入、AutoPlay、接受序列回放及原始调度。

| 测试编号 | 验收 | 计划方法 |
|---|---|---|
| PROD-GESTURE-TEST-001 | 全部 | 审查时间单位、候选优先级、同刻反例、数据预算、工具字段和设备方案。冻结每个分支的预期 |
| PROD-GESTURE-TEST-002 | AC-001 | 三类单独与混合谱面、无序对象、重复键、非法方向、边缘目标、重叠起点、并发及文件上限、音频不足、错误模块和试校互斥。核对两端哈希与 ID |
| PROD-GESTURE-TEST-003 | AC-002 | 单指、双指、交叉不换手、先按后放、先放后按、换手窗边界、旧指取消、重复 DOWN、同 ID 复用、候选等距。逐事件核对检查进度和唯一归属 |
| PROD-GESTURE-TEST-004 | AC-003 | 四方向、逆向、横向分量临界、位移差 1 单位、时间差 1 ns、多个 MOVE、UP 达标、提前松手、无后续输入、CANCEL 与定位重建 |
| PROD-GESTURE-TEST-005 | AC-003、005 | Trace 的 DOWN、MOVE、静止、孤立 MOVE、无样本跨越、相邻目标、被占用手指及混合抢占。验证一事件一次消费，自动输入全命中 |
| PROD-GESTURE-TEST-006 | AC-004、005 | 正负零校准、迟到释放、暂停、后台、Surface 销毁、换手前后 seek、Flick 途中 seek、录制前缀、ReplayFull、EOF 与故障。用旧协议和新策略执行原调度、四档 Replay 及损坏文件负例 |
| PROD-GESTURE-TEST-007 | AC-001、006 | 真机执行路径交叉、主动换手、方向 Flick 和连续 Trace，比较视口缩放与重建前后对齐。记录参与者对方向、持有者及终态的原始回答 |
| PROD-GESTURE-TEST-008 | AC-005、006 | Windows Debug/Release、Linux sanitizer、架构、实时路径与四模块设备性能。保留实际刷新率、帧间隔、最长帧、资源峰值、旧录制结果和差距清单 |

## 关键预期（手算示例）

以下是手算样例，非运行结果。采用校准后歌曲毫秒。除列出的事件外无其他对象竞争。

| 输入 | 预期 |
|---|---|
| Slide 从 1000 到 1600，A 已持有并通过此前检查。1300 时 B 在目标圆按下，A 仍在圆内，同刻 A 释放 | B 接管，A 释放不结算，B 保留下一检查点。后续正确跟踪并在终点释放可命中 |
| 上例交换两条同刻事件 | A 先提前释放，Slide 已 MISS。B 不能重新起按 |
| 向右 Flick，T=2000，中心 (4000,5000) 起按，2020 移到 (5200,5600) | 轴向 1200、横向 600，达到边界。若 y 改为 5601 且没有后续输入则到期 MISS |
| Trace 中心 (5000,5000)，窗内仅有 (4000,5000) 和 (6000,5000) 两次未绑定 MOVE | 两个采样均在圆外，不能推测中间触摸，超时 MISS |
| Trace 在 T−50 ms 收到孤立中心 MOVE，同 ID 后续 UP | MOVE 立即 Hit，UP 无结果。提前 1 ns 且无后续 MOVE 时为 StartTimeout |
| 两条 Slide 在同一检查点重合，两持有者均在圆内，第三指在中心 DOWN | 小 ID 对象换手，大 ID 不变。同纳秒再来一个新指时只允许另一条换手 |
| 新 DOWN 同时可接管 Slide 和命中 Trace | 仅 Trace 命中。旧指仍持有 Slide |
| Flick 在 T 起按，T+50 ms 达标 UP 或同位置 CANCEL | 分别为 Hit 和 Cancel。晚 1 ns 则先 EndTimeout |
| 自动事件数 1000001 且 PCM 不足 | ChartParseError。降至 1000000 且其余合法时为 InvalidArgument |

## 共用样例与预算

TEST-002～007 使用 hrk-gesture-1，PCM 时长 6 s，按下列顺序编号。两个 Slide 从 1000 到 2000 ms，在 y=5000 上分别从 x=2000 到 8000 和反向直线运动。四个 Flick 中心 (5000,5000)，2500、3000、3500、4000 ms 依次左、右、上、下。两个 Trace 在 4500、4800 ms，中心 (3000,5000)、(7000,5000)。每轨 18 个检查点，合计 52 条自动输入，8 Hit、800 分。另录仅持有第一轨并在 1500 ms 换手的版本，第二轨漏按。双轨交叉不换手另测。

TEST-002 对 §2 每个上限测试等值与超一，加入相切、闭区间三重重叠、非法谱面叠加短音频。TEST-006 对 §4.1 注入混键及满槽，区分采集失败和录制满。TEST-007 在同一设备原始及调整后视口记录像素尺寸和代际，核对五个基准点及交叉点。左右手分别接管，先记录方向、接管手和终态回答，再对照正式输入与画面。

## 设备与证据

沿用[设备流程](../../../tests/DEVICE.md)和[Arc 基线](../arc-reference/test-plan.md)。固定同一构建和校准，分开报告显示请求值与实际模式。真人操作后先询问再展示事件记录。未发生有效换手时须补采，不得以 AutoPlay 代替。缺少必要设备或真人材料时记 BLOCKED。软件提交时间不证明物理延迟。

## S2 主机执行入口

[hrk_gesture_tests](../../../tests/gesture_tests.cpp) 中 parser 和 sample 对应 TEST-002 主机部分，transfers 和 sample 对应 TEST-003，gestures 对应 TEST-004、005。sample 使用[混合谱面](../../../tests/data/charts/gesture_mixed.json)及六秒内存 PCM，同时从自动序列构造独立换手输入。可用 ctest --test-dir build/host -C Debug -R hrk_gesture_tests --output-on-failure 单独复测。S3 检查定位和双端身份，真机操作留在 S4。

## S3 复测入口

1. TEST-002、007 使用 hrk_gesture_tests 检查归一化视口与绘制失败，使用 hrk_headless --scene gesture 加练习谱面、音频和 1500 核对交叉。比较普通、注入和性能 HAP 内练习资产与仓库字节。
2. TEST-006 的 reconstruction、capacity 用例覆盖换手前后、Flick 中途定位、暂停回退、重复中断、停止、录制满和故障。hrk_mania_integration 复用时钟夹具，在三种偏移下运行 Gesture，并对缺键、混合键、错误模块、哈希与策略做反例测试。
3. 对[合成记录](../../../evidence/PROD-GESTURE/2026-12-30-s3/test.jsonl)运行 python tools/check-device-traces.py，检查 100 次原调度及四档各 100 次回放。S4 对实际设备记录另跑同样检查，按[设备流程](../../../tests/DEVICE.md)复核手势和呈现。
