# HRK 系统设计

v0.3.0 [手势模块 S3 设计](specs/product/gesture-reference/design.md)讨论连续跟踪、主动换手、方向位移和滑过触发，记录 Replay 重建、采集隔离与双端绘制。公共接口不变。

v0.2.0 [Arc 设计](specs/product/arc-reference/design.md)评估连续跟踪、双指中断、带状几何和固定相机投影，选用 CPU 投影与可选深度三角形批次。S2 已实现轨迹编译与规则，复用 Session 和 Replay v2，S3 共用场景投影，接入 GLES 与 Headless 批次记录。S4 修正判定框提示与视口比例，判定窗口不变。

v0.1.4fix [设计](specs/product/mania-feedback/design.md)讨论如何从正式规则状态派生持有标记和逐对象解释，保持显示、输入与计分相互独立。

v0.1.4 [Mania 设计](specs/product/mania-reference/design.md)讨论第二模块的装配、轨道与持有状态、逻辑中断和回放兼容。S1 已批准，S3 已接入通用中断接口、双版本回放及原调度重建。架构边界及回归见[S5 签收记录](specs/product/mania-reference/validation.md)。

需求来源：[系统规格](SPEC.md) 与 [产品规格](specs/product/rhythm-kernel/spec.md)。

v0.1.3 [设计（含 S3 试校与重现）](specs/product/timing-calibration/design.md)讨论音频采样、局前试校、判定与绘制时间分离、触摸提示及历史轨迹重现。现有架构未改变。

v0.1.2 [运行时可靠性设计（S1 已评审）](specs/product/runtime-reliability/design.md)涵盖音频资源、时钟监测、Session 收尾、Harmony 控制与诊断。TASK-003～006 已实现定位故障收尾、旧轨迹隔离、播放进度监测、命令与生命周期控制、故障状态和运行轨迹重放，见功能设计 §5～8。TASK-007 的帧采样边界见 §9。

## 架构

采用 C++17 Kernel、Game API、Platform API 和 Render API；ReferenceGame 通过接口接入，Headless / Harmony 提供平台实现，Composition Root 完成组装。
Harmony 应用外壳采用 Stage / ArkTS / ArkUI，Native 层承载实时运行。方案细节见 [功能设计](specs/product/rhythm-kernel/design.md)。

## 目录职责

| 路径 | 职责 |
|---|---|
| specs/product/rhythm-kernel | v0.1.0 规格五件套及验收契约 |
| specs/product/input-reliability | v0.1.1 输入可靠性五件套及根因报告；[调查设计](specs/product/input-reliability/design.md)，TASK-002 采集和 TASK-003 离线工具已实现，S4 决策及 TASK-006 实现见设计 §9～10 |
| specs/engineering、specs/process | 未来工程与流程功能入口，当前无实例 |
| src | kernel、interface、games、platform、app 的 C++ / ArkTS 实现 |
| tests | 按 AC 建立的主机自动化测试、固定夹具与设备步骤 |
| tools | 模板治理和构建辅助工具 |
| evidence | 新运行证据与内容哈希；设备验收单独记录 |
| docs/archive/pre-reset | 旧文档及历史证据，不作为当前事实源 |
| build | 忽略入库的临时检查及构建目录 |

工具链见 [TOOLCHAIN](docs/TOOLCHAIN.md)，决策入口见 [ADR](docs/adr/README.md)。
