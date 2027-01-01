# HRK 系统设计

需求来源见[系统规格](SPEC.md)。

## 架构

采用 C++17 Kernel、Game API、Platform API 和 Render API；ReferenceGame 通过接口接入，Headless / Harmony 提供平台实现，Composition Root 完成组装。
Harmony 应用外壳采用 Stage / ArkTS / ArkUI，Native 层承载实时运行。方案细节见 [功能设计](specs/product/rhythm-kernel/design.md)。

接入步骤、接口原型与数据定义见[内核开发指南](docs/developer/README.md)。

## 设计导航

| 主题 | 设计依据 |
|---|---|
| 原始调度、输入重排与时钟 | [输入调查与修复 §9～10](specs/product/input-reliability/design.md)、[采样与试校](specs/product/timing-calibration/design.md) |
| 故障收尾、生命周期与帧采样 | [运行时可靠性 §5～9](specs/product/runtime-reliability/design.md) |
| 多轨、持有中断与判定解释 | [Mania 装配与双版本回放](specs/product/mania-reference/design.md)、[显示与计分隔离](specs/product/mania-feedback/design.md) |
| 连续触摸与多指交接 | [Arc 的 CPU 投影与深度三角形批次](specs/product/arc-reference/design.md)、[手势跟踪与回放重建](specs/product/gesture-reference/design.md) |

## 目录职责

| 路径 | 职责 |
|---|---|
| specs/product | [各版本五件套](specs/product/README.md)及验收附件 |
| specs/engineering、specs/process | 未来工程与流程功能入口，当前无实例 |
| src | kernel、interface、games、platform、app 的 C++ / ArkTS 实现 |
| tests | 按 AC 建立的主机自动化测试、固定夹具与设备步骤 |
| tools | 模板治理和构建辅助工具 |
| evidence | 新运行证据与内容哈希；设备验收单独记录 |
| docs/archive | [历次验证、变更及重构前快照](docs/archive/README.md) |
| build | 忽略入库的临时检查及构建目录 |

工具链见 [TOOLCHAIN](docs/TOOLCHAIN.md)，决策入口见 [ADR](docs/adr/README.md)。

## 内核发布分支

[ENG-KERNEL-RELEASE · P0](specs/engineering/kernel-release/spec.md) · [任务](specs/engineering/kernel-release/tasks.md) · [验证](specs/engineering/kernel-release/validation.md)

[PROD-TIMING-SYNC · 演奏计时与音画同步](specs/product/timing-sync/design.md)
