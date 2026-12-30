# HRK 后续路线

更新于 2026-12-30。v0.1.4 已签收，v0.1.4fix 带阻塞项签收了 S5 阶段材料。v0.2.0 S4 验收 PASS，S5 已签收，未发布。v0.3.0 及以后仍为候选。

## 已签收基线

| 版本 | 已完成内容 | 记录 |
|---|---|---|
| v0.1.0 | C++17 内核、ReferenceGame、Headless 与 Harmony 组合运行、确定性 Replay | [签收记录](acceptance/v0.1.0.md) |
| v0.1.1 | 输入追踪、LateInput 原因调查、跨帧重排、原调度与设备回归 | [验证记录](../specs/product/input-reliability/validation.md) |
| v0.1.2 | 播放异常恢复、控制与生命周期、时钟监测及故障轨迹重放 | [签收记录](../specs/product/runtime-reliability/validation.md) |
| v0.1.3 | 时钟与时延统计、节拍试校、时间补偿及触摸提示 | [签收记录](../specs/product/timing-calibration/validation.md) |
| v0.1.4 | Mania 多轨和弦、长按中断、双版本回放与双模块回归 | [签收记录](../specs/product/mania-reference/validation.md) |
| v0.2.0 | Arc 双指跟踪、3D 判定平面、原调度与回放验证 | [签收记录](../specs/product/arc-reference/validation.md) |

## v0.1.4fix 遗留复测

已完成[两局全 MISS 调查](../specs/product/mania-feedback/investigation.md)和反馈功能。真人报告特效与显示比例影响辨识。[S5 阶段签收](acceptance/v0.1.4fix.md)保留 AC-006，整体验收 BLOCKED、未发布。后续按[原测试计划](../specs/product/mania-feedback/test-plan.md)在相同设备、布局和校准下改善并复测，由原版本单独结案。

## v0.2.0 连续触摸、Arc 轨迹判定与 3D 玩法场景

承接 Arcaea Module 迁移研究。已实现独立的第三个参考模块，将固定轨道持有扩展到连续位置跟踪，验证双指交叉、时间纵深、透视投影和跨端回放。首版使用自定义谱面，交付可复用能力与差距清单，第三方格式、资源兼容和完整迁移另行评估。

| 顺序 | 阶段工作 | 交付依据 |
|---|---|---|
| S1 已批准 | 冻结迁移范围、判定时序、几何接口及容量 | [规格](../specs/product/arc-reference/spec.md)、[设计](../specs/product/arc-reference/design.md) |
| S2 主机完成 | 第三模块、轨迹编译、检查点、双指和中断 | [任务计划](../specs/product/arc-reference/tasks.md) |
| S3 已集成 | 接入 3D 场景、Harmony 操作、Headless 对照及离线工具 | [设计](../specs/product/arc-reference/design.md) |
| S4 已通过 | 投影精度、真人辨识、三模块兼容与性能回归 | [测试计划](../specs/product/arc-reference/test-plan.md) |
| S5 已签收 | 已归档证据、差距与未验证能力，未发布 | [验证记录](../specs/product/arc-reference/validation.md) |

### 沿用的基线与测量限制

v0.1.4 已验证暂停或 seek 打断长按后的结果重建。Arc 已验证轨迹检查进度与触点位置恢复，并沿用 v0.1.3 校准。前版 DAL-W20 请求 120 Hz 后仍为 60 Hz，持续 120 FPS 待验证。软件绘制提交数据不能证明屏幕实际显示延迟。自动时钟纠偏与按音频设备保存配置留待取得测量证据后再决定。

## 后续候选

| 版本 | 方向 | 需要回答的问题 |
|---|---|---|
| v0.3.0 | PJSK Module、Slide、Flick、Trace、Multi-touch ownership | 从固定归属扩展到换手和触点转移时，哪些跟踪、取消和录制能力可以复用？ |
| v0.4.0 | Phigros Module、Dynamic JudgeLine、任意坐标变换 | 从固定判定平面扩展到动态判定线时，如何保持坐标逆变换、时钟与回放一致？ |

每次引入玩法时记录对 `src/games/`、`src/interface/` 和 `src/kernel/` 的实际改动。以新增模块能否复用内核、是否需要在内核加入玩法分支来评估抽象边界。
