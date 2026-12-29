# HRK 后续路线

更新于 2026-12-29。v0.1.4 已签收归档，未发布。v0.2.0 及以后为候选，需分别规格化和审批。

## 已签收基线

| 版本 | 已完成内容 | 记录 |
|---|---|---|
| v0.1.0 | C++17 内核、ReferenceGame、Headless 与 Harmony 组合运行、确定性 Replay | [签收记录](acceptance/v0.1.0.md) |
| v0.1.1 | 输入追踪、LateInput 原因调查、跨帧重排、原调度与设备回归 | [验证记录](../specs/product/input-reliability/validation.md) |
| v0.1.2 | 播放异常恢复、控制与生命周期、时钟监测及故障轨迹重放 | [签收记录](../specs/product/runtime-reliability/validation.md) |
| v0.1.3 | 时钟与时延统计、节拍试校、时间补偿及触摸提示 | [签收记录](../specs/product/timing-calibration/validation.md) |
| v0.1.4 | Mania 多轨和弦、长按中断、双版本回放与双模块回归 | [签收记录](../specs/product/mania-reference/validation.md) |

## v0.1.4 Mania 多轨参考规则与长按

本轮增加第二个 Game Module，用多轨和弦、Tap 与 Hold 检查内核能否复用时间、输入、生命周期和回放能力。保留 ReferenceGame 默认入口，Headless 和 Harmony 已运行同一规则。

| 顺序 | 阶段工作 | 交付依据 |
|---|---|---|
| S1 已批准 | 定稿谱面、判定窗口、触点归属、中断和录制兼容方案 | [规格](../specs/product/mania-reference/spec.md)、[设计](../specs/product/mania-reference/design.md) |
| S2 已完成 | 装配模块，建立多轨、Tap、Hold 与 AutoPlay 主机对照 | [任务计划](../specs/product/mania-reference/tasks.md) |
| S3 已完成 | 集成生命周期、回放、离线工具与 Harmony 操作场景 | [任务计划](../specs/product/mania-reference/tasks.md) |
| S4 验证通过 | 双端核对判定和录制，回归旧模块、历史数据及真机性能 | [测试计划](../specs/product/mania-reference/test-plan.md) |
| S5 已签收归档 | 登记真实签收依据、架构改动及遗留限制 | [验证记录](../specs/product/mania-reference/validation.md) |

已验证暂停或 seek 打断长按后的结果重建。沿用 v0.1.3 校准。DAL-W20 请求 120 Hz 后仍为 60 Hz，持续 120 FPS 待验证。示例谱面明确预备拍、空拍与音符对应关系。软件绘制提交数据不能证明屏幕实际显示延迟。自动时钟纠偏与按音频设备保存配置留待取得测量证据后再决定。

## 后续候选

| 版本 | 方向 | 需要回答的问题 |
|---|---|---|
| v0.2.0 | Arcaea Module 迁移研究、Continuous Touch、3D Playfield、Arc | 从固定轨道持有扩展到连续轨迹时，哪些触点归属与中断机制可复用？如何表达空间判定？ |
| v0.3.0 | PJSK Module、Slide、Flick、Trace、Multi-touch ownership | 多个对象如何分配和转移触点？ |
| v0.4.0 | Phigros Module、Dynamic JudgeLine、任意坐标变换 | 动态判定线如何复用内核时间轴与渲染接口？ |

每次引入玩法时记录对 `src/games/`、`src/interface/` 和 `src/kernel/` 的实际改动。以新增模块能否复用内核、是否需要在内核加入玩法分支来评估抽象边界。
