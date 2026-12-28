# HRK 后续路线

更新于 2026-12-28。v0.1.2 选用方案 A，已完成 TASK-001～008，用户已签收，未发布。后续版本号与范围均为候选，需分别规格化和审批。

## 已签收基线

| 版本 | 已完成内容 | 记录 |
|---|---|---|
| v0.1.0 | C++17 内核、ReferenceGame、Headless 与 Harmony 组合运行、确定性 Replay | [签收记录](acceptance/v0.1.0.md) |
| v0.1.1 | 输入追踪、LateInput 原因调查、跨帧重排、原调度与设备回归 | [验证记录](../specs/product/input-reliability/validation.md) |
| v0.1.2 | 播放异常恢复、控制与生命周期、时钟监测及故障轨迹重放 | [签收记录](../specs/product/runtime-reliability/validation.md) |

## v0.1.2 运行时可靠性与异常恢复

播放中定位失败、时钟长期不推进、控制命令清理输入和暂停失败可能影响判定或会话状态。先明确后端出错时如何停止、保留已提交结果并恢复使用，再引入依赖连续触摸的新玩法。

| 顺序 | 计划工作 | 交付依据 |
|---|---|---|
| 1（已完成） | 审查四项风险，冻结恢复与轨迹兼容契约 | [规格](../specs/product/runtime-reliability/spec.md)、[设计](../specs/product/runtime-reliability/design.md) |
| 2（已完成） | 故障注入、定位恢复、时钟监测、命令与生命周期控制、诊断及组合故障验证 | [TASK-002～006](../specs/product/runtime-reliability/tasks.md) |
| 3（已完成） | 旧轨迹、Replay、性能及真机回归通过，已签收归档 | [测试计划](../specs/product/runtime-reliability/test-plan.md)、[验证记录](../specs/product/runtime-reliability/validation.md) |

本轮不调整 40 ms 输入余量，不增加校准界面或新玩法。工程改进随相关功能安排，优先覆盖可复现故障、状态转换和长期回归。

## 后续候选

| 版本 | 方向 | 需要回答的问题 |
|---|---|---|
| v0.1.3 | AudioClock 精度、Calibration 与低延迟反馈 | 如何分开测量时钟漂移、输入提交和显示延迟？能否在保留确定性判定的前提下提供即时反馈？ |
| v0.1.4 | Mania Reference Ruleset、Multi-lane、Tap / Hold Note | 多指归属、迟到释放、CANCEL、seek 和 EOF 如何影响长按？第二套规则能否同时运行于 Headless 与 Harmony？ |
| v0.2.0 | Arcaea Module 迁移研究、Continuous Touch、3D Playfield、Arc | 如何表达连续轨迹和空间判定？ |
| v0.3.0 | PJSK Module、Slide、Flick、Trace、Multi-touch ownership | 多个对象如何分配和转移触点？ |
| v0.4.0 | Phigros Module、Dynamic JudgeLine、任意坐标变换 | 动态判定线如何复用内核时间轴与渲染接口？ |

每次引入玩法时记录对 `src/games/`、`src/interface/` 和 `src/kernel/` 的实际改动。以新增模块能否复用内核、是否需要在内核加入玩法分支来评估抽象边界。
