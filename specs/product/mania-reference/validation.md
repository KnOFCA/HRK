# v0.1.4 验证记录

2026-12-28 初稿仅编写规划文档并更新路线图。参考提交 `e7134a3` 对应 [v0.1.3 签收归档](../timing-calibration/validation.md)。初稿阶段未实现、未构建、未执行测试或自动文档检查。前版结果与计划中的预期样例均不计作本轮证据。

## 2026-12-29 S5 签收归档

当前会话用户明确回复“批准 S4 验收，进入 S5 签收归档，完成后等待”。据此登记签收人和日期，TASK-008 完成。规格修订 2，AC-001～006 PASS，状态 Accepted，未发布。

- [归档清单](../../../evidence/PROD-MANIA/2026-12-29-task008/manifest.json)和[校验和](../../../evidence/PROD-MANIA/2026-12-29-task008/SHA256SUMS)对应本地验证标签 `refs/tags/validation/PROD-MANIA/2026-12-29`，指向 `0b1cbbf4806607a167419635240a3c0da047391e`。该提交保留签收前的规格与验证状态。
- S2、S3、S4 共 53 条校验和通过。规格、设计和 149 份实现及验证输入与 S4 摘要相符。与 Git 快照比对时有 40 份文件仅换行不同，证据文件字节一致。S5 沿用 S4 测试结果，未修改产品或重跑真机测试。
- 架构变更和回归详见下文。两局真人均为 4 MISS，三指并发已实测，400 分来自 AutoPlay。DAL-W20 实际为 60 Hz，持续 120 FPS 与物理音画延迟未经验证。

## 2026-12-29 S4 主机与设备验证

用户要求“进入 S4，完成后等待”。工作区基线 e7134a3。实现完成，AC-001～006 验证 PASS。S4 当时尚未签收或发布。见[证据清单](../../../evidence/PROD-MANIA/2026-12-29-s4/manifest.json)、[逐局结果](../../../evidence/PROD-MANIA/2026-12-29-s4/samples.json)与[校验和](../../../evidence/PROD-MANIA/2026-12-29-s4/SHA256SUMS)。S3 标准与注入采集包沿用原摘要，新增隔离探针仅改变测试入口、谱面和控制调度。已恢复标准包。

| 验收 | 结果与可复核证据 |
|---|---|
| AC-001 | PASS。默认 ReferenceGame，停止后切换 Mania。四轨 JSON 与 PCM 在 S3 已核对包内字节，本轮 HAP 摘要相同。真机 gameId 2、rule 1、哈希 10273991705421879244，与主机加载及完整判定 ID 匹配。非法谱面、状态互斥和容量见 hrk_mania_tests |
| AC-002 | PASS。主机覆盖轨界、FIFO、窗口和纳秒误差。真机 AutoPlay 四个 PERFECT、400 分，判定 ID 4、3、2、1。真人第三指在 1423 ms 点按，超出起点窗，按 1550 ms 加 1 ns 超时 |
| AC-003 | PASS。用户确认两次真人操作，共 485、621 条输入，峰值分别两指、三指，均无迟到和溢出。两局都是 4 MISS。第一局两头同时命中，一指 1562.594 ms 早放，另一指尾窗超时。第二局两持有期间第三指点按，尾部释放约晚 65、141 ms。注入 4766288 交换两指位置后独立释放，两个 Hold 都 PERFECT。已核对完整判定及 owner 隔离 |
| AC-004 | PASS。正负零偏移与故障注入见 hrk_mania_integration。设备 4829354 暂停前先收到 CANCEL，4865308 退后台在水位 1455142969 ns 写入一次中断。4953476 在双持期间定时暂停并回退，保留分支第 63 条为 1150000000 ns 中断，两轨按序 MISS。4903151 停止时仅 2 条记录、2 个已判对象，按 1455078907 ns 截止重建。无未来补判 |
| AC-005 | PASS。18 份真机录制每份 30、60、90、120 Hz 各 100 轮，合计 7200 轮，含中止前缀。9 份注入 Play 轨迹各重建原调度 100 次，计 900 次，完整且采集丢失为零。第二局真人录制在设备再次回放与原结果一致。旧 mixed 固定回放 300 分、3 PERFECT、1 MISS，旧策略回归通过 |
| AC-006 | PASS。DAL-W20 / OpenHarmony-7.0.0.130，3036×1952，默认校准 0/0 ms、提示关闭。全宽与缩放后判定线实测横向约 [41,2995)、[336,2699)，长按头中心约 410/1887、631/1813 px，与第 1、3 轨相符。实际触摸归一化横坐标分别约 0.125/0.623 和 0.125/0.625。已重建 Surface、切换模块并回归校准入口。架构、实时路径和实测性能见下 |

表内注入编号使用 runId 的末七位。设备采样只证明软件和显示模式观测。两次真人操作未获得全命中，完整 400 分样本来自 AutoPlay。控制探针 4928897、4953476 在重新锚定时分别拒绝 8、16 条 MOVE，旧 epoch 与早于水位各占一半，另清理 24、16 条 MOVE。前一次起按超过窗口，第二次双持命中后定位中断。未将注入标为真人。

### 连续 60 秒采样

四轮均完成 60 个帧桶，每轮 4 次 activeMode 均为 60 Hz。请求 120 Hz 后未切至 120 Hz，无法证明持续 120 FPS。按既有 60 FPS 门限判定，未以请求值替代实测值。ReferenceGame 124 个对象，Mania 隔离测试包 8 轨 1008 个对象，四轮均全命中。未据此推断物理音画延迟。

| 模块 | 请求 Hz | 最低 FPS | P95 ms | 最大间隔 ms |
|---|---:|---:|---:|---:|
| ReferenceGame | 默认 60 | 60 | 16.6363 | 17.2710 |
| ReferenceGame | 120 | 59 | 16.6375 | 33.2628 |
| Mania | 默认 60 | 60 | 16.6364 | 17.2176 |
| Mania | 120 | 59 | 16.6375 | 33.2808 |

### 改动边界与回归

- src/interface/game 增加录制版本及默认持续状态接口。src/kernel/gameplay 负责提交、控制、分支与合并游标，replay 负责双版本校验与编码，diagnostics 负责模块身份和控制边界快照，base/runtime 增加录制故障原因。内核未依赖具体轨道规则。
- src/games/mania 独立负责谱面、判定、自动输入、绘制和计分。src/app 负责模块装配、命令行和页面，src/platform/harmony/entry.cpp 负责原生切换和一致快照。ReferenceGame、音频回调和底层触摸适配代码保持原样。
- Windows [Debug](../../../evidence/PROD-MANIA/2026-12-29-s4/verified-Debug.txt)、[Release](../../../evidence/PROD-MANIA/2026-12-29-s4/verified-Release.txt) 和 [Linux ASan/UBSan](../../../evidence/PROD-MANIA/2026-12-29-s4/linux-verified.txt) 各 14/14。MANIA-RT-001 对双持、2000 次 MOVE、绘制、暂停、seek、恢复与 EOF 检查加载后 new 计数无增加。架构检查与既有故障、时钟、提示、历史轨迹测试通过。
- 复核时解压清单目录中的 .gz 至独立目录。注入文件按 runId 配对运行 [设备检查器](../../../tools/check-device-traces.py)。其余样本按[测试计划](test-plan.md)指定模块、相应谱面与音频。八轨基线使用解压的 mania_performance.json 和 performance.wav，四轨使用 mania_mixed.json 和 mania_clicks.wav。

Git Bash 运行 `bash tools/sdd/check.sh` 退出 0，FAIL=0、BLOCKED=0，522 个链接无失效，23 份清单来源检查无错误。`git diff --check` 通过。

### 首次失败与复测

Linux 首次通过命令行传递脚本时临时路径丢失，改为标准输入传脚本并使用完整工作区快照，WSL 的 G 盘挂载提示不影响 D 盘输入。首次 ReferenceGame 基线约 53 秒时提前结束，未计入结果，重跑取得完整样本。最初将单击和双指移动串入一个 uinput 调用被设备拒绝，分两条命令执行后采集成功。首次中止前缀回归下一轮加载失败，原因是测试程序未退出上一轮 Playing。补充停止操作后原样本四档 400 次及原调度 100 次通过，未改产品代码。汇总脚本初次读取了错误的 ingress 字段名，已按实际 ingressCount 核对逐局统计。

## 2026-12-29 S3 集成验证

授权见[规格](spec.md)元数据。基线 e7134a3 加工作区，[清单](../../../evidence/PROD-MANIA/2026-12-29-s3/manifest.json)与[校验和](../../../evidence/PROD-MANIA/2026-12-29-s3/SHA256SUMS)登记版本、命令、产物摘要与验收范围。build/ 下的本地产物不入库。

| 检查 | 实际结果 |
|---|---|
| 主机构建与回归 | Windows Visual Studio 2022，CMake 3.27.3。按清单分别执行 Debug 和 Release，CTest 各 14/14 PASS，覆盖旧版固定回放、历史轨迹、校准、故障与架构检查 |
| TEST-005 主机部分 | PASS。双持时后台暂停再销毁 Surface 只写一次中断。定位重建、截断、暂停失败、停止、自然超时与满 1000000 条输入后拒绝下一条的分支均按独立断言验证 |
| TEST-006 主机部分 | PASS。人工设计的合成 Play 与 AutoPlay 各用 30、60、90、120 Hz 调度，每档 100 次，每种构建共 800 次。完整判定与分数一致。覆盖 116 字节同刻三记录、截断、保留位、身份冲突和无持有中断。旧版未知版本用例改用 3，同时拒绝仅把 v1 版本号改为 2 的文件 |
| 原调度与离线工具 | PASS。偏移 −30、0、+30 ms 对应暂停水位 1360、1360、1330 ms。每个样本在第 5 条中断，前缀 2 MISS，推进至完局 4 MISS。核对逐操作中断时间、编译身份及命令行结果，篡改中断时间或哈希后拒绝 |
| TEST-007 场景准备 | PASS。主机检查起点、尾端、Tap 对线和跨屏 Hold 裁剪。标准签名 HAP 与 --mania --injected 采集签名 HAP 均构建成功，直接读取包内 JSON、WAV 核对 SHA-256，与工作区逐字节一致。未安装、未执行设备注入或真人操作 |

首次编译因离线工具 JSON 数组工厂名和 outcomeSchema 参数错误失败，修正后构建通过。首次全量 Release 为 13/14，重复导出命中同名保护。改用每轮独立目录后，集成测试连续两次通过，最终全量结果见上表。原始故障未通过关闭检查绕过。

Git Bash 执行 `bash tools/sdd/check.sh`，退出 0，FAIL=0、BLOCKED=0，508 个链接无失效，22 份清单来源检查无错误。

S3 停在 TASK-006。S4 待核对真机多指、双端回放、实际绘制、性能与完整回归。未签收、未发布。

## 2026-12-28 S2 主机验证

用户明确回复“批准 S1 规格，进入 S2，完成后等待”。基线 e7134a3 加工作区，Windows / Visual Studio 2022 / CMake 3.27.3。[证据清单](../../../evidence/PROD-MANIA/2026-12-28-s2/manifest.json)记录内容摘要。下方 S1 的 Pending 和 NotRun 为历史状态。

- `cmake -S . -B build/host`，分别以 Release、Debug 执行 `cmake --build build/host --config CONFIG --parallel 6` 和 `ctest --test-dir build/host -C CONFIG --output-on-failure -j 3`。分别 12/12 PASS，包含旧模块固定回放、架构、校准、轨迹及运行时回归。
- TEST-002 PASS（AC-001 主机部分）。验证 4、5、8 轨，稳定身份、原始字节哈希、非法 JSON 与时间边界、切换限制、错模块、失败重载和短 PCM。100000 个 Tap 生成 200000 条事件，得 10000000 分，超限拒绝。
- TEST-003 PASS（AC-002 主机）。核对浮点轨界、±50 ms 与外侧 1 ns、反轨序同刻按键、重复空击及跳帧超时顺序。
- TEST-004 PASS（AC-003 主机）。核对双持、跨轨、非持有者、提前释放、尾窗、取消、超时和 ID 复用。Session 在 1200 ms 水位拒绝 1100 ms 释放，1500 ms 同 ID 按下未抢占，原持有在 2000 ms 成功释放。
- `build/host/Release/hrk_headless.exe --auto mania tests/data/charts/mania_mixed.json tests/data/audio/short_test.wav` 返回 400 分、4 PERFECT、0 MISS，顺序 4、3、2、1，误差均 0 ns。
- `cmake --build build/harmony-native --parallel 4` 链接 libhrk_entry.so 成功，CMake 提示未知系统 OHOS。未打包或运行设备。AC-004～006、双端验证及整体验收未执行。

## S1 技术评审

2026-12-28，基线 e7134a3，规格修订 2。PROD-MANIA-TEST-001 人工静态检查记录（待审批）。对照 game.h、session.cpp、replay.cpp、tests/input_trace_tests.cpp 与历史规格，确认 v1 缺少控制次序，内部满额暂停需在 Session 处理。复核 §2～5 的纳秒边界、所有权、同刻顺序、分支回收与绘制预算。32+28×1100000=30800032 字节，最多 200000 条自动输入。评审结论见[设计](design.md)。审批 Pending，未执行产品测试。

`git diff --check` 无报错。Git Bash 执行 `bash tools/sdd/check.sh` 首次退出 1，工作流术语缺失及反向依赖导致检查失败。修正规格 §7 后复测退出 0，FAIL=0、BLOCKED=0，487 个链接无失效，20 份既有证据清单检查无错误。此结果仅覆盖文档治理。

| 验收项 | S1 计划证据 | S1 当时状态 |
|---|---|---|
| AC-001 | 模块选择、谱面编译及双端身份对照 | NotRun |
| AC-002 | 轨道边界、Tap 和弦、时序与分数 | NotRun |
| AC-003 | Hold 所有权、释放和终态序列 | NotRun |
| AC-004 | 校准、控制中断、seek 与故障对照 | NotRun |
| AC-005 | AutoPlay、Replay、原调度与旧格式兼容矩阵 | NotRun |
| AC-006 | 真机操作、显示、性能和架构改动报告 | NotRun |

后续按[测试计划](test-plan.md)逐次登记版本、构建配置、环境、操作或命令、期望、实际、首次失败及复测、证据路径与哈希。分别记录真人与合成输入、完整局与中止前缀、必要设备限制。签收和发布状态以[规格元数据](spec.md)为准。
