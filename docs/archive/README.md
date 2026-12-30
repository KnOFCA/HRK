# 历史文档与证据

## 重建后至 v0.3.0 S5

归档前的 Git 版本为 `8f8025712be5e763a24985a5362d0ccfa13e6f70`。历史清单中的文档哈希对应记录时的文件，核对时使用对应版本。

| 查阅内容 | 入口 |
|---|---|
| 文档重建时的任务和检查条件 | [迁移台账](migration.md) · [路径映射](../migration/SDD_ARCHITECTURE_MIGRATION.md) |
| v0.1.0 主机、模拟器、真机、真人补测及 CI 故障 | [验证原文](v0.1.0.md) |
| v0.1.1 至 v0.3.0 各阶段的验证摘要 | [历史记录](validation.md) |
| 规划、审批、实施与签收的先后顺序 | [变更明细](changes.md) |

各次运行的原始证据保留在 [evidence](../../evidence/README.md) 的原路径。按版本查找最终结论、未通过项和清单请用[验证索引](../../VALIDATION.md)。

## 重构前历史资料

pre-reset 保存原始需求、旧 README、实现说明、开源记录、设备检查步骤及原始验证报告。原文件未改写，哈希见 [快照清单](pre-reset/snapshot-hashes.json)。

**Historical evidence not reproducible**：原实现已按用户要求移除，缺少绑定的可复现源码和稳定验证引用，不能将历史 PASS 用于当前仓库或发布。
快照中的旧路径、构建命令、文件存在声明和“本轮”等描述只属于重构前状态。归档不作为当前需求来源；当前产品规范见 [系统规格](../../SPEC.md)。

- [原 README](pre-reset/README-original.md)
- [旧架构说明](pre-reset/docs/ARCHITECTURE.md)
- [旧软件验证](pre-reset/docs/VALIDATION_v0.1.0.md)
- [旧设备清单](pre-reset/docs/DEVICE_ACCEPTANCE.md)
- [旧第三方记录](pre-reset/docs/OPEN_SOURCE.md)
