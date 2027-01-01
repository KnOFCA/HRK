# HRK 系统规格

## 1. 目标与范围

HRK 面向音游内核与 Game Module 开发者。v0.1.0 验证同一 ReferenceGame 在 Headless 与 Harmony Backend 中组合运行，及相同谱面、规则版本和 Replay 的确定性。
具体范围、非目标、接口和验收均由下方功能规格定义。

## 2. 跨功能约束

- 功能需求以 spec.md 为唯一来源；设计、任务、测试计划只引用需求。
- 使用模板的 SDD 状态与审批流程；2026-09-19 用户明确要求“完成v0.1.0迭代”，授权本版本实现及验证。
- 历史代码的实现选择不能自动升级为新需求，历史 PASS 不能作为当前验证。
- 凭据、机器签名材料和构建产物不入库。应用代码与测试须从获批规格重新建立。
- C++17 内核的 Native 技术路线必须保留；模板 ArkTS / ArkUI 仅用于 Harmony 应用外壳。

## 3. 功能索引

| Feature ID | 产品规格 | 优先级 |
|---|---|---|
| PROD-TIMING-SYNC | [演奏计时与音画同步](specs/product/timing-sync/spec.md) | P0/P1 |
| PROD-HRK | [v0.1.0 内核原型](specs/product/rhythm-kernel/spec.md) | P0 |
| PROD-INPUT-RELIABILITY | [v0.1.1 输入可靠性](specs/product/input-reliability/spec.md) | P1，确认核心正确性缺陷后升级 P0 |
| PROD-RUNTIME-RELIABILITY | [v0.1.2 运行时可靠性与异常恢复](specs/product/runtime-reliability/spec.md) | P0/P1 |
| PROD-TIMING-CALIBRATION | [v0.1.3 时钟精度、校准与低延迟反馈](specs/product/timing-calibration/spec.md) | P0/P1 |
| PROD-MANIA | [v0.1.4 Mania 多轨参考规则与长按](specs/product/mania-reference/spec.md) | P0/P1 |
| PROD-MANIA-FEEDBACK | [v0.1.4fix Mania 真人可玩性与判定反馈](specs/product/mania-feedback/spec.md) | P0/P1 |
| PROD-ARC | [v0.2.0 连续触摸、Arc 轨迹判定与 3D 玩法场景](specs/product/arc-reference/spec.md) | P0/P1 |
| PROD-GESTURE | [v0.3.0 Slide、Flick、Trace 与多指换手](specs/product/gesture-reference/spec.md) | P0/P1 |

审批与生命周期以各功能规格的 front matter 为准。见[验证与签收索引](VALIDATION.md)。

## 4. 系统接口与验收

- [演奏计时与音画同步](specs/product/timing-sync/spec.md) §3、§8、§9 更新 Runtime 重排 Play 的曲尾条件和采样检查。归档轨迹沿用历史策略。

- 公共接口、时间域、Replay 及依赖边界见[内核规格](specs/product/rhythm-kernel/spec.md)。输入重排和旧版兼容范围见[输入可靠性 §4.9～4.10](specs/product/input-reliability/spec.md)。
- 故障状态、健康阈值、命令清理和轨迹兼容见[运行时可靠性 §2～5](specs/product/runtime-reliability/spec.md)。[时间偏移与提示](specs/product/timing-calibration/spec.md)沿用默认判定。
- [Mania](specs/product/mania-reference/spec.md)保留 ReferenceGame 行为。[反馈扩展](specs/product/mania-feedback/spec.md)沿用 Mania 的规则和 Replay 契约。
- [Arc](specs/product/arc-reference/spec.md)复用 Replay v2，引入可选几何接口与独立采集策略。[手势模块](specs/product/gesture-reference/spec.md)沿用公共接口，已签收模块的契约保持有效。

系统验收引用各功能规格的 AC 与[测试策略](TEST_PLAN.md)。文档治理检查不能替代 Headless、Harmony 或设备验证。

## 内核发布分支

[ENG-KERNEL-RELEASE · P0](specs/engineering/kernel-release/spec.md) · [任务](specs/engineering/kernel-release/tasks.md) · [验证](specs/engineering/kernel-release/validation.md)
