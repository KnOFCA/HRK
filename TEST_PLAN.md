# HRK 测试策略

## v0.3.0 S4

[手势模块测试计划](specs/product/gesture-reference/test-plan.md)覆盖三类手势、同刻换手、控制重建、真人辨识和四模块回归。通过条件见[规格 §5](specs/product/gesture-reference/spec.md)，TEST-001 已评审，TEST-002～005 主机规则部分通过，S3 已验证双端构建、主机绘制与重建，S4 已执行真机注入、四模块性能及设备回放矩阵，三轮真人结果见功能验证记录。

## v0.2.0 已签收

[Arc 测试计划](specs/product/arc-reference/test-plan.md)涵盖轨迹插值、双指归属、投影、分支重建、真人辨识和三模块回归。验收见[规格 §5](specs/product/arc-reference/spec.md)，TEST-001 已评审，TEST-002～008 已执行主机和真机对照，结果见[验收记录](specs/product/arc-reference/validation.md)。

## v0.1.4fix S4

[真人可玩性与反馈测试计划](specs/product/mania-feedback/test-plan.md)覆盖两局全 MISS 复现、反馈准确性、真人理解、双模块及性能对照。验收见[规格 §5](specs/product/mania-feedback/spec.md)，进度见[验证记录](specs/product/mania-feedback/validation.md)。

## v0.1.4 验收

[Mania 测试计划](specs/product/mania-reference/test-plan.md)覆盖多轨判定、触点归属、长按中断、回放和双模块回归。验收见[规格 §6](specs/product/mania-reference/spec.md)。TEST-001～008 已完成，AC-001～006 PASS。S4 真机、性能及完整回归结果和 S5 签收依据见[验证记录](specs/product/mania-reference/validation.md)。

## v0.1.3 S4

[时钟与校准测试计划](specs/product/timing-calibration/test-plan.md)覆盖漂移及延迟复算、试校、时间补偿、提示隔离、跨版本回放与真机性能。验收见[规格 §6](specs/product/timing-calibration/spec.md)。TEST-001～008 PASS，见[验证记录](specs/product/timing-calibration/validation.md)。

## v0.1.2 已签收

[运行时可靠性测试计划](specs/product/runtime-reliability/test-plan.md)覆盖故障注入、时钟边界、控制命令交错、生命周期及兼容性回归。验收见[规格 §6](specs/product/runtime-reliability/spec.md)。TEST-001～008 已通过，实测与限制见[验证记录](specs/product/runtime-reliability/validation.md)。

## v0.1.1 已签收

输入可靠性与 LI-001～LI-004 的回归范围见 [测试计划](specs/product/input-reliability/test-plan.md)，通过条件见 [规格](specs/product/input-reliability/spec.md)。AC-001～006 PASS。TASK-007 已执行 TEST-006～008，包含 Linux sanitizer、真机与重复回放。见[设备步骤](tests/DEVICE.md)。

## 文档迁移验收

1. 原始需求、旧文档及已有证据保留快照并校验 SHA-256；迁移不丢失原 TC 编号。
2. 系统文档、功能五件套、三领域入口、模板治理工具齐全，相对链接全部有效。
3. 旧 app、core、tools 中的 HRK 脚本、CI、CMake、格式配置、out 与 .hvigor 已移除；src / tests 只有说明。
4. 当前产品状态明确为 NotStarted / NotRun / NotAccepted，历史证据单独标记。
5. 在 HRK 根目录执行 `bash tools/sdd/check.sh`，覆盖 lint、链接、provenance、工具自测、必需文件及模板演练。

## 产品验收

按 [功能测试计划](specs/product/rhythm-kernel/test-plan.md) 映射全部 AC 和原 TC 用例；门禁由 [功能规格](specs/product/rhythm-kernel/spec.md) 及附件定义。
产品测试从当前源码重新执行；文档检查 PASS 不表示功能或发布通过。

```powershell
cmake --build build/host --config Debug
ctest --test-dir build/host -C Debug --output-on-failure
node tools/check-architecture.mjs
python tools/harmony/harmony_build.py --project src/app/harmony --deveco "<DevEco Studio>" --no-repair-links
```

正式结果逐 TC 保存到 evidence/PROD-HRK；设备步骤见 [DEVICE](tests/DEVICE.md)。
