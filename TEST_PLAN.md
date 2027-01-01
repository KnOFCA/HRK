# HRK 测试策略

按[产品索引](specs/product/README.md)查找各版本的验收标准和 AC 到测试的映射。实测结果见[验证索引](VALIDATION.md)。

| 测试计划 | 主要覆盖范围 |
|---|---|
| [v0.3.0 手势与换手](specs/product/gesture-reference/test-plan.md) | 手势仲裁、主动换手、控制重建与四模块回归 |
| [v0.2.0 Arc](specs/product/arc-reference/test-plan.md) | 连续轨迹、双指归属、投影、分支重建与三模块回归 |
| [v0.1.4fix Mania 反馈](specs/product/mania-feedback/test-plan.md) | 全 MISS 复现、反馈准确性、真人理解与性能对照 |
| [v0.1.4 Mania](specs/product/mania-reference/test-plan.md) | 多轨判定、触点归属、长按中断与双版本回放 |
| [v0.1.3 时钟与校准](specs/product/timing-calibration/test-plan.md) | 时延复算、试校、提示隔离和历史轨迹重现 |
| [v0.1.2 运行时可靠性](specs/product/runtime-reliability/test-plan.md) | 故障注入、时钟边界、命令交错与生命周期 |
| [v0.1.1 输入可靠性](specs/product/input-reliability/test-plan.md) | LateInput 分类、原调度重建、修复与设备回归 |
| [v0.1.0 内核原型](specs/product/rhythm-kernel/test-plan.md) | ReferenceGame、Headless 与 Harmony 的原始 TC 对照 |

## 通用检查

产品测试从当前源码重新执行；文档检查 PASS 不表示功能或发布通过。

```powershell
cmake --build build/host --config Debug
ctest --test-dir build/host -C Debug --output-on-failure
node tools/check-architecture.mjs
python tools/harmony/harmony_build.py --project src/app/harmony --deveco "<DevEco Studio>" --no-repair-links
```

v0.1.0 正式结果逐 TC 保存到 evidence/PROD-HRK；设备步骤见 [DEVICE](tests/DEVICE.md)。

## 内核发布分支

[ENG-KERNEL-RELEASE · P0](specs/engineering/kernel-release/spec.md) · [任务](specs/engineering/kernel-release/tasks.md) · [验证](specs/engineering/kernel-release/validation.md)

[PROD-TIMING-SYNC · 演奏计时与音画同步](specs/product/timing-sync/test-plan.md)
