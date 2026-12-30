# HRK 后续路线

更新于 2026-12-30。v0.2.0 已签收归档，未发布。v0.3.0 S5 已带阻塞项签收，AC-006 真人辨识仍阻塞产品验收。v0.4.0 仍为候选。v0.1.4fix 的反馈可读性复测单列。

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

## v0.3.0 Slide、Flick、Trace 与多指换手

承接 PJSK Module 迁移研究，拟用独立的第四个参考模块 gesture 验证三类操作和触点转移。重点检查新旧手指交接、同刻输入次序及采样缺口如何影响判定，并用既有 Replay v2 重建。首版使用自定义谱面，第三方格式、资源兼容与完整迁移另行评估。

| 顺序 | 阶段工作 | 交付依据 |
|---|---|---|
| S1 已批准 | 定稿手势时窗、仲裁、换手、录制和容量 | [规格](../specs/product/gesture-reference/spec.md)、[设计](../specs/product/gesture-reference/design.md) |
| S2 已批准 | 模块装配、混合谱面、三类规则与自动输入 | [任务计划](../specs/product/gesture-reference/tasks.md) |
| S3 已批准 | 双端展示、控制重建与离线工具接入 | [设计](../specs/product/gesture-reference/design.md) |
| S4 FAIL | 真人反馈移动和显示过快，未形成有效换手。跨端回放及性能通过 | [测试计划](../specs/product/gesture-reference/test-plan.md) |
| S5 已带阻塞项签收 | 已归档。保留 AC-006，待真人复测后重新核对产品验收条件 | [签收与解除条件](acceptance/v0.3.0.md) |

### 沿用的基线与测量限制

v0.1.4 已验证暂停或 seek 打断长按后的结果重建。Arc 已验证轨迹检查进度与触点位置恢复，并沿用 v0.1.3 校准。前版 DAL-W20 请求 120 Hz 后仍为 60 Hz，持续 120 FPS 待验证。软件绘制提交数据不能证明屏幕实际显示延迟。自动时钟纠偏与按音频设备保存配置留待取得测量证据后再决定。

## 后续候选

| 版本 | 方向 | 需要回答的问题 |
|---|---|---|
| v0.4.0 | Phigros Module、Dynamic JudgeLine、任意坐标变换 | 扩展到动态判定线时，如何在同一歌曲时刻执行坐标逆变换、方向判定和触点归属，并保持回放一致？ |

每次引入玩法时记录对 `src/games/`、`src/interface/` 和 `src/kernel/` 的实际改动。以新增模块能否复用内核、是否需要在内核加入玩法分支来评估抽象边界。
