# HRK 任务索引

[产品文档索引](specs/product/README.md)按版本列出任务与对应规格、设计、测试和验证。后续候选见[路线图](docs/ROADMAP.md)。

[演奏计时与音画同步](specs/product/timing-sync/tasks.md) 的八项内核任务已于 2027-01-01 [签收归档](docs/acceptance/timing-sync.md)。

## 待复测

| 任务 | 未完成项 | 解除条件 |
|---|---|---|
| [v0.3.0 TASK-007](specs/product/gesture-reference/tasks.md) | 真人辨识与有效换手 | [AC-006 复测范围](docs/acceptance/v0.3.0.md) |
| [v0.1.4fix TASK-007](specs/product/mania-feedback/tasks.md) | 持有和终态反馈可读性 | [AC-006 对照条件](docs/acceptance/v0.1.4fix.md) |

## v0.1.1 LateInput 工作项定义（已关闭）

[输入可靠性规格](specs/product/input-reliability/spec.md)沿用下列编号。两轮原始基线见[v0.1.0 补测](docs/archive/v0.1.0.md)，后续结论见[调查报告](specs/product/input-reliability/root-cause.md)。

| 工作项 | 调查与完成条件 | 状态 |
|---|---|---|
| LI-001 原因定位 | 区分平台分发延迟、事件乱序、重复事件、音频/输入时钟映射及水位推进；保留可复现输入与时间线，给出有证据的根因 | DONE |
| LI-002 事件类型 | 对被拒绝的 DOWN/MOVE/UP/CANCEL 分别计数，记录 pointer、原始时间、映射时间、接收时间和拒绝原因；采集方式不得破坏实时路径约束 | DONE（AC-001；设备性能回归另属 AC-006） |
| LI-003 判定影响 | 对比接收前原始输入、接受输入和判定结果，确认是否改变 PERFECT/MISS、分数或 pointer 生命周期；不能仅凭已接受 Replay 一致认定无影响 | DONE |
| LI-004 修复及回归 | 先完成规格与设计评审，再实施修复；覆盖双指、密集 MOVE、暂停恢复、EOF 和不同刷新率；重跑真机与 Headless 并记录残余拒绝的边界 | DONE |


[文档迁移任务](docs/archive/migration.md)和[历次迭代明细](docs/archive/changes.md)已归档。

## 内核发布分支

[ENG-KERNEL-RELEASE · P0](specs/engineering/kernel-release/spec.md) · [任务](specs/engineering/kernel-release/tasks.md) · [验证](specs/engineering/kernel-release/validation.md)
