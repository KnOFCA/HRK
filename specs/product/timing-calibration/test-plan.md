# v0.1.3 测试计划（S4 已执行）

S3 主机用 `ctest --test-dir build/host -C Release -R hrk_calibration_tests -V` 运行[校准夹具](../../../tests/calibration_tests.cpp)。TEST-004 检查样本、草稿提交接口和异常映射，TEST-005～006 交叉测试偏移和提示开关，TEST-007 核对重放与坏轨迹。另以 [hrk_input_trace_tests](../../../tests/input_trace_tests.cpp) 覆盖 ReplayFull 与热路径分配。真实触摸、音频路由、页面操作、Surface 和平台时延见 [S4 验证记录](validation.md)。

验收以[规格 §6](spec.md)为准。保留原始时间对、控制操作、事件顺序、配置快照和结果。使用相同谱面、PCM、输入与控制调度做单变量对照。真人试校、自动注入、原调度重现及 Replay 分开统计。

| 测试编号 | 验收 | 计划方法 |
|---|---|---|
| PROD-TIMING-CALIBRATION-TEST-001 | 全部 | 逐条审查单位、正负号、闭区间、初始化、暂停和故障状态、版本矩阵与证据采集条件，独立推导预期 |
| PROD-TIMING-CALIBRATION-TEST-002 | AC-001 | 构造 host 前进 10 s、song 分别前进 10 s、10 s ±1 ms 的采样对，预期 0、±100 ppm。加入重复、缺失、倒序、停滞、单点段、长帧及重锚，核对分类和分段 |
| PROD-TIMING-CALIBRATION-TEST-003 | AC-002 | 以 1～100 ms 等差序列复算分位数。交错同指复用、拒绝、无命中、漏帧、负间隔、零有效样本和采集溢出，核对各阶段分母及缺失原因 |
| PROD-TIMING-CALIBRATION-TEST-004 | AC-003 | 覆盖预备拍、匹配窗边界及相邻 1 ns、11/12/16 有效拍、重复与漏拍、正负半值舍入及越界建议。执行取消、确认、归零、加载失败、局内修改、后台中断和进程重启 |
| PROD-TIMING-CALIBRATION-TEST-005 | AC-004 | 以 B、V 各自负极值、零、正极值交叉运行。覆盖 m−B 小于零、等于 W、到期边界两侧、跨指同刻、密集 MOVE、队列满、seek、短曲、D±1 ns、EOF 超时和 ReplayFull。核对可见位置与判定独立性 |
| PROD-TIMING-CALIBRATION-TEST-006 | AC-005 | 对照开关，覆盖同帧短按、双指、同 ID 复用、未提交即拒绝、先提示后拒绝、绘制失败、容量超限、生命周期清理与 Surface 重建，逐事件核对首次可绘制帧 |
| PROD-TIMING-CALIBRATION-TEST-007 | AC-004、006 | 重现三种历史策略与新策略，构造缺配置、混合版本及篡改时间负例。对正负补偿生成的 Replay 改变本地设置，在 Headless 按 30/60/90/120 Hz 各重复 100 次，比对完整判定、顺序及分数 |
| PROD-TIMING-CALIBRATION-TEST-008 | AC-001～006 | 沿用[运行时回归](../runtime-reliability/test-plan.md)与[设备流程](../../../tests/DEVICE.md)。执行 Windows、Linux sanitizer、架构、故障和性能回归。真机完成试校、正常播放、暂停恢复、seek、后台、EOF、重载与触摸反馈采集 |

## 真机记录

每组保留设备型号、系统、音频输出、实际刷新率、构建哈希、场景时长及有效样本数。固定配置分别切换采集和预览，区分静态画面与触摸期间的刷新率。比较零配置与正负偏移时的提交分布、提示先于接受的次数、暂存峰值、丢弃和迟到原因。保留长帧与异常段，注明物理显示或声学测量是否可用。未取得必要真机证据时按实际原因登记 BLOCKED。

## S1 补充对照

S2 用 `ctest --test-dir build/host -C Release -R hrk_timing_trace -V` 运行[零配置对照](../../../tests/timing_trace.cpp)与[统计断言](../../../tests/check-timing.mjs)。另用 hrk_runtime_trace 验证新旧采集容量。

- TEST-002、003 在 S2 先以合成记录复算。1～100 ms 的 P50/P95/P99/max 应为 50/95/99/100 ms。核对 unknownClock、失败重试、无结果路径和各分母。验证双源槽大小、总分配量及查询序列。
- TEST-004、005 增加 10.5 s 试校结束、输出切换、非法类型、加载状态冲突、D 小于或等于 150 ms、t=W 且 now 未达常规阈值、t=maxTime±1 ns。以[设计 §3](design.md)为到期对照，检查 2047/2048/2049 条跨帧留存与 ReplayFull 优先级。
- TEST-006、007 逐项核对[规格 §8](spec.md)的提示队列满、失败后成功、重复提交、断链、旧策略夹带新键、配置变更重载及残缺汇总。S4 同设备同场景做采集与提示开关四组对照，关闭采集组用既有帧统计及最终 Replay 对照，不补造事件读数。
