# HRK 验证与签收索引

S5 阶段签收保留了两项未通过的 AC-006。v0.3.0 真人手势辨识失败，v0.1.4fix 的反馈可读性仍待复测。两项分别按各自的签收记录处理。

| 版本 | 验证结果 | 产品验收 | 记录与清单 |
|---|---|---|---|
| 演奏计时与音画同步内核 | PASS | Accepted（内核） | [验证](specs/product/timing-sync/validation.md) · [清单](evidence/PROD-TIMING-SYNC/2027-01-01-archive/manifest.json) · [签收](docs/acceptance/timing-sync.md) |
| v0.3.0 手势与换手 | FAIL | NotAccepted | [验证](specs/product/gesture-reference/validation.md) · [清单](evidence/PROD-GESTURE/2026-12-30-s5/manifest.json) · [阶段签收](docs/acceptance/v0.3.0.md) |
| v0.2.0 Arc | PASS | Accepted | [验证](specs/product/arc-reference/validation.md) · [清单](evidence/PROD-ARC/2026-12-30-task008/manifest.json) |
| v0.1.4fix Mania 反馈 | BLOCKED | NotAccepted | [验证](specs/product/mania-feedback/validation.md) · [清单](evidence/PROD-MANIA-FEEDBACK/2026-12-29-s5/manifest.json) · [阶段签收](docs/acceptance/v0.1.4fix.md) |
| v0.1.4 Mania | PASS | Accepted | [验证](specs/product/mania-reference/validation.md) · [清单](evidence/PROD-MANIA/2026-12-29-task008/manifest.json) |
| v0.1.3 时钟与校准 | PASS | Accepted | [验证](specs/product/timing-calibration/validation.md) · [清单](evidence/PROD-TIMING-CALIBRATION/2026-12-28-task008/manifest.json) |
| v0.1.2 运行时可靠性 | PASS | Accepted | [验证](specs/product/runtime-reliability/validation.md) · [清单](evidence/PROD-RUNTIME-RELIABILITY/2026-12-28-task008/manifest.json) |
| v0.1.1 输入可靠性 | PASS | Accepted | [验证](specs/product/input-reliability/validation.md) · [清单](evidence/PROD-INPUT-RELIABILITY/2026-12-27-task008/manifest.json) |
| v0.1.0 内核原型 | PASS | Accepted | [验证](specs/product/rhythm-kernel/validation.md) · [清单](evidence/PROD-HRK/2026-09-20-final/manifest.json) · [签收](docs/acceptance/v0.1.0.md) |

每行只代表该版本的验证范围。清单链接指向签收阶段或初始验收，分阶段运行见各功能验证记录。

## 补测与历史记录

- v0.1.0 的[命令、环境、早期失败和 CI 修复](docs/archive/v0.1.0.md)、[真机清单](evidence/PROD-HRK/2026-09-20-physical-final/manifest.json)和[真人清单](evidence/PROD-HRK/2026-09-20-human-final/manifest.json)分别保留。
- [历次阶段摘要](docs/archive/validation.md)记录 v0.1.1 起的中间结果。[重构前快照](docs/archive/README.md)只作历史参考。

## 内核发布分支

[ENG-KERNEL-RELEASE · P0](specs/engineering/kernel-release/spec.md) · [任务](specs/engineering/kernel-release/tasks.md) · [验证](specs/engineering/kernel-release/validation.md)
