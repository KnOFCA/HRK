# 演奏计时与音画同步内核签收

2027-01-01，当前会话用户明确要求“确认签收本轮内核迭代，完成归档，提交并推送到 dev 分支，同步到主分支”。

[PROD-TIMING-SYNC](../../specs/product/timing-sync/spec.md) 的内核范围为 Accepted。八项任务覆盖输入曲尾、时间估计、可选呈现、诊断、校准和确定性。Debug、Release 各通过 AC01–AC18、16 组独立复核测试和 18 项 CTest。两组专项测试同时属于 CTest，数量不累加。详见[验证记录](../../specs/product/timing-sync/validation.md)。

| 内容 | 引用 |
|---|---|
| dev 实现与复核证据 | `03ea3f0`，`validation/PROD-TIMING-SYNC/2027-01-01` |
| master 内核分发 | `365681e`，见[外部工程验证](../../specs/engineering/kernel-release/validation.md) |
| 归档证据 | [清单](../../evidence/PROD-TIMING-SYNC/2027-01-01-archive/manifest.json) |

签收不覆盖 PFH 接入、DAL-W20 物理音画差和主观体验，未设生产平滑参数。旧 render 路径仍可使用。回退及轨迹策略见[接入指南](../developer/session.md#演奏计时与音画同步)。未指定新版本号。
