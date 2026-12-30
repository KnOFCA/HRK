# HRK 系统规格

## 1. 目标与范围

HRK 面向音游内核与 Game Module 开发者。v0.1.0 验证同一 ReferenceGame 在 Headless 与 Harmony Backend 中组合运行，及相同谱面、规则版本和 Replay 的确定性。
具体范围、非目标、接口和验收均由下方功能规格定义。v0.1.0～v0.1.4 和 v0.2.0 已签收。v0.1.4fix 的阻塞项单独跟踪。v0.2.0 未发布。

## 2. 跨功能约束

- 功能需求以 spec.md 为唯一来源；设计、任务、测试计划只引用需求。
- 使用模板的 SDD 状态与审批流程；2026-09-19 用户明确要求“完成v0.1.0迭代”，授权本版本实现及验证。
- 历史代码的实现选择不能自动升级为新需求，历史 PASS 不能作为当前验证。
- 凭据、机器签名材料和构建产物不入库。应用代码与测试须从获批规格重新建立。
- C++17 内核的 Native 技术路线必须保留；模板 ArkTS / ArkUI 仅用于 Harmony 应用外壳。

## 3. 功能索引

| Feature ID | domain | 规格 | 优先级 | 状态来源 |
|---|---|---|---|---|
| PROD-HRK | product | [rhythm-kernel](specs/product/rhythm-kernel/spec.md) | P0 | 规格 front matter |
| PROD-INPUT-RELIABILITY | product | [v0.1.1 输入可靠性](specs/product/input-reliability/spec.md) | P1，确认核心正确性缺陷后升级 P0 | TASK-001～008 完成，AC-001～006 及工具验证 PASS；整体状态以 front matter 为准 |
| PROD-RUNTIME-RELIABILITY | product | [v0.1.2 运行时可靠性与异常恢复](specs/product/runtime-reliability/spec.md) | P0/P1，TASK-001～008 完成，验收 PASS，已签收，未发布 |
| PROD-TIMING-CALIBRATION | product | [v0.1.3 时钟精度、校准与低延迟反馈](specs/product/timing-calibration/spec.md) | P0/P1，S4 验证 PASS，S5 已签收归档，未发布 |
| PROD-MANIA | product | [v0.1.4 Mania 多轨参考规则与长按](specs/product/mania-reference/spec.md) | P0/P1，Approved，S4 PASS，S5 已签收归档，未发布 |
| PROD-MANIA-FEEDBACK | product | [v0.1.4fix Mania 真人可玩性与判定反馈](specs/product/mania-feedback/spec.md) | P0/P1，Approved，AC-006 BLOCKED，S5 已带阻塞项签收 |
| PROD-ARC | product | [v0.2.0 连续触摸、Arc 轨迹判定与 3D 玩法场景](specs/product/arc-reference/spec.md) | P0/P1，Approved，S4 验收 PASS，S5 已签收归档，未发布 |
| PROD-GESTURE | product | [v0.3.0 Slide、Flick、Trace 与多指换手](specs/product/gesture-reference/spec.md) | P0/P1，Approved，S5 已带阻塞项签收，AC-006 FAIL，产品未通过验收 |

v0.1.1 S4 已定稿，Play 行为差异和旧版兼容范围见功能规格 §4.9～4.10。TASK-008 已归档并签收，v0.1.0 签收基线保留。

## 4. 系统接口与验收

v0.3.0 [手势参考模块](specs/product/gesture-reference/spec.md)涉及触点仲裁、换手和手势重建。S1 已批准，沿用公共接口，已签收模块的契约保持有效。

v0.2.0 [Arc 参考模块](specs/product/arc-reference/spec.md)涉及连续判定、投影和录制兼容。S1 已批准。S2 复用 Replay v2。S3 增加可选几何接口与独立采集策略。

v0.1.4fix 扩展呈现与判定解释。[调查底稿](specs/product/mania-feedback/investigation.md)记录八项历史判定复现与观测边界，现行规则和 Replay 契约继续以 v0.1.4 为准。

v0.1.4 [模块选择、持有中断与录制兼容规格](specs/product/mania-reference/spec.md)已批准，ReferenceGame 保留原有行为。

v0.1.3 已签收归档。时间偏移、提示与轨迹策略见[功能规格](specs/product/timing-calibration/spec.md)，默认判定沿用已签收版本。

v0.1.2 的故障状态、健康阈值、命令清理和轨迹兼容契约见[功能规格 §2～5](specs/product/runtime-reliability/spec.md)。定位恢复、时钟监测、命令输入清理与生命周期控制、故障报告和轨迹重放按该规格 §2～5 执行。后续版本规划见[路线图](docs/ROADMAP.md)。

公共接口、时间域、Replay 及依赖边界见 [功能规格](specs/product/rhythm-kernel/spec.md)。
系统验收引用该规格的 AC 与 [测试策略](TEST_PLAN.md)，不以文档治理检查替代 Headless、Harmony 或设备验证。
