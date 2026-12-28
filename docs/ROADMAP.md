# HRK 后续路线

更新于 2026-12-28。v0.1.2 已签收，未发布。v0.1.3 已签收归档，未发布。v0.1.4 及以后为候选，需分别规格化和审批。

## 已签收基线

| 版本 | 已完成内容 | 记录 |
|---|---|---|
| v0.1.0 | C++17 内核、ReferenceGame、Headless 与 Harmony 组合运行、确定性 Replay | [签收记录](acceptance/v0.1.0.md) |
| v0.1.1 | 输入追踪、LateInput 原因调查、跨帧重排、原调度与设备回归 | [验证记录](../specs/product/input-reliability/validation.md) |
| v0.1.2 | 播放异常恢复、控制与生命周期、时钟监测及故障轨迹重放 | [签收记录](../specs/product/runtime-reliability/validation.md) |
| v0.1.3 | 时钟与时延统计、节拍试校、时间补偿及触摸提示 | [签收记录](../specs/product/timing-calibration/validation.md) |

## v0.1.3 时钟精度、校准与低延迟反馈

本轮先量化音频时间轴与系统时钟的相对变化，分开记录触摸送达、判定提交和画面提交。玩家可通过节拍试校调整触摸和画面，并选择在正式判定前看到中性触摸提示。规格保留音频时间参考、既有故障处理和 Replay 确定性。

| 顺序 | 计划工作 | 交付依据 |
|---|---|---|
| S1 已评审 | 评审测量边界、校准方向、首尾输入、容量和兼容策略 | [规格](../specs/product/timing-calibration/spec.md)、[设计](../specs/product/timing-calibration/design.md) |
| S2 已通过 | 建立时钟观测和零偏移对照 | [任务计划](../specs/product/timing-calibration/tasks.md) |
| S3 已实现 | 开发试校、时间补偿、触摸提示及轨迹工具 | [任务计划](../specs/product/timing-calibration/tasks.md) |
| S4 验证通过 | 核对延迟分布、判定及历史重放，执行真机验证 | [测试计划](../specs/product/timing-calibration/test-plan.md) |
| S5 已归档 | 用户签收，保留测试谱面与物理测量限制 | [验证记录](../specs/product/timing-calibration/validation.md) |

每阶段结束后等待用户指令。后续实测触摸补偿增加的等待及暂存压力。软件绘制提交数据不能证明屏幕实际显示延迟。自动时钟纠偏与按音频设备保存配置留待取得测量证据后再决定。

## 后续候选

| 版本 | 方向 | 需要回答的问题 |
|---|---|---|
| v0.1.4 | Mania Reference Ruleset、Multi-lane、Tap / Hold Note | 同一补偿如何作用于按下与释放？多指归属、迟到释放、CANCEL、seek 和 EOF 如何影响长按？第二套规则能否同时运行于 Headless 与 Harmony？ |
| v0.2.0 | Arcaea Module 迁移研究、Continuous Touch、3D Playfield、Arc | 如何表达连续轨迹和空间判定？ |
| v0.3.0 | PJSK Module、Slide、Flick、Trace、Multi-touch ownership | 多个对象如何分配和转移触点？ |
| v0.4.0 | Phigros Module、Dynamic JudgeLine、任意坐标变换 | 动态判定线如何复用内核时间轴与渲染接口？ |

每次引入玩法时记录对 `src/games/`、`src/interface/` 和 `src/kernel/` 的实际改动。以新增模块能否复用内核、是否需要在内核加入玩法分支来评估抽象边界。
