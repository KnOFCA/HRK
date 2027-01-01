# HRK 变更记录

## 2027-01-01 · 演奏计时与音画同步（内核已签收）

[签收记录](../acceptance/timing-sync.md) · dev 实现 `03ea3f0` · master 内核 `365681e`。

修复正输入偏移的曲尾等待和按更新次数超时。新增独立时钟、校准与诊断，宿主可选用 renderTimed。新运行时轨迹需显式指定计时策略，见[接入说明](../developer/session.md)和[主机验证](../../specs/product/timing-sync/validation.md)。

## 内核开发文档

新增[开发指南](../developer/README.md)，覆盖主机录制与回放、会话状态、数据定义、错误处理和玩法与平台接口。

## 文档整理

按版本集中[产品文档](../../specs/product/README.md)和[验证结论](../../VALIDATION.md)。归档旧迁移条件、阶段摘要和验证原文，保留证据路径及原有审批、验收结果。

## 版本回顾

| 版本 | 主要变化 |
|---|---|
| v0.3.0 | Slide、Flick、Trace 与多指换手。[阶段签收](../acceptance/v0.3.0.md)保留真人辨识问题。 |
| v0.2.0 | Arc 双指跟踪、3D 判定平面与回放验证 |
| v0.1.4fix | [两局全 MISS 调查](../../specs/product/mania-feedback/investigation.md)、持有标记与逐项结算。[阶段签收](../acceptance/v0.1.4fix.md)保留可读性问题。 |
| v0.1.4 | Mania 多轨和弦、长按中断与双版本回放 |
| v0.1.3 | 时钟统计、节拍试校、时间补偿与触摸提示 |
| v0.1.2 | 播放异常恢复、生命周期、时钟监测与故障重放 |
| v0.1.1 | [LateInput 调查](../../specs/product/input-reliability/root-cause.md)、跨帧重排与原调度重建 |
| v0.1.0 | C++17 内核、ReferenceGame、Headless 与 Harmony 双端运行及确定性 Replay |

[完整变更明细](../archive/changes.md)保留从文档重建到 v0.3.0 S5 的逐次记录。

## 内核发布分支

[ENG-KERNEL-RELEASE · P0](../../specs/engineering/kernel-release/spec.md) · [任务](../../specs/engineering/kernel-release/tasks.md) · [验证](../../specs/engineering/kernel-release/validation.md)
