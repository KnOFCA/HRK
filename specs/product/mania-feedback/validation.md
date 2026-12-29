# v0.1.4fix 验证记录

## 2026-12-29 · S1～S3

基线为 [v0.1.4 签收记录](../mania-reference/validation.md)对应的 02f7848。最初仅授权文档，随后用户明确确认按 v0.1.4fix 草案分阶段实施至真机实测后等待。规格修订 2，未签收、未发布。见[本轮证据](../../../evidence/PROD-MANIA-FEEDBACK/2026-12-29-s4/manifest.json)。

- TEST-001。审查正式状态、水位、分支、内存、降级与双模块隔离。保留一次歌曲采样，交换成功才开始计时。规则对象及每项明细均有编译期预算检查。旧模块使用空视图。草案首次 SDD 检查报 C9 术语缺失和 C2 反向依赖，补充 §6 并移除反向依赖后复测通过。
- TEST-002。新旧主机分别用 hrk_headless --replay mania 复现两局。新版本已在 tests/check-mania.mjs 固定回归。见[八项证据链](investigation.md)和[第一局](../../../evidence/PROD-MANIA-FEEDBACK/2026-12-29-s4/human-first-pages.json)、[第二局](../../../evidence/PROD-MANIA-FEEDBACK/2026-12-29-s4/human-2-pages.json)解释。未发现需要更改判定规则的证据。
- TEST-003～005。hrk_mania_tests 核对同刻 UP、取消与中断、窗边界、无输入与超时。hrk_mania_integration 核对双持、跨轨、同帧点击、八轨连续终态、首帧交换失败、300 ms 边界、暂停、定位、停止和保留前缀。开关对照同一调度，判定和录制字节相同，分数均 300。两组回放各按 30、60、90、120 Hz 每档 100 次核对明细、判定和计分。
- TEST-007。Windows 用 cmake --build build/host --config CONFIG --parallel 6 和 ctest --test-dir build/host -C CONFIG --output-on-failure -j 3。[Debug](../../../evidence/PROD-MANIA-FEEDBACK/2026-12-29-s4/Debug.txt)、[Release](../../../evidence/PROD-MANIA-FEEDBACK/2026-12-29-s4/Release.txt) 各 14/14。Linux 首次 PATH 含括号导致命令解析失败，改用明确路径。Clang 在旧 tests/hrk_tests.cpp:87 触发 -Wunevaluated-expression，未修改旧测试。使用 WSL Ubuntu GCC、Ninja、Debug、HRK_SANITIZE=ON、CMAKE_EXE_LINKER_FLAGS=-no-pie，UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/fix-gcc -j 3 --output-on-failure，[ASan/UBSan](../../../evidence/PROD-MANIA-FEEDBACK/2026-12-29-s4/gcc.txt) 14/14。覆盖架构、旧轨迹、故障、校准和双模块回归。

## S4 · DAL-W20 / OpenHarmony-7.0.0.130

按[设备步骤](../../../tests/DEVICE.md)用 DevEco Studio 构建 Debug 签名包。普通包执行 python tools/harmony/harmony_build.py --project src/app/harmony --deveco IDE --module entry@default --task assembleHap --no-repair-links。隔离包使用 python tools/harmony/build-input-capture.py --deveco IDE --baseline off --hz HZ，Mania 加 --mania，关闭判定反馈另加 --no-feedback。记录[帧桶和摘要](../../../evidence/PROD-MANIA-FEEDBACK/2026-12-29-s4/performance.json)。隔离包的轨迹采集均关闭，八轨性能页面沿用四轨操作提示，仅作自动性能采样。普通包仍为四轨。

| 模块与反馈 | 请求 Hz | 实测 Hz | 最低帧桶 | p95 ms | 最大间隔 ms |
|---|---:|---:|---:|---:|---:|
| Mania 开 | 60 | 60 | 54 | 16.6376 | 116.384 |
| Mania 关 | 60 | 60 | 59 | 16.6332 | 33.2541 |
| ReferenceGame | 60 | 60 | 59 | 16.6390 | 34.6284 |
| Mania 开 | 120 | 60 | 59 | 16.6359 | 33.6024 |
| Mania 关 | 120 | 60 | 58 | 16.6342 | 35.6111 |
| ReferenceGame | 120 | 60 | 59 | 16.6417 | 33.2679 |

六轮各 60 桶，按 60 FPS 门限 PASS。每轮四次 activeMode 均为 60 Hz，无法证明持续 120 FPS。第一轮最大间隔 116.384 ms，保留为观察项，单轮不能确认与反馈开关的因果关系。Mania 每轮 1008 PERFECT，ReferenceGame 每轮 124 PERFECT。相同请求下 Mania 开关两组 .json 和 .replay 分别逐字节一致。

普通包冷启动默认 ReferenceGame。停止后切至四轨，反馈默认开启。普通包演示的第 1、3 轨释放后出现独立 PERFECT，画面时间约 2.21 秒。设备端保存 Replay 并用 hrk_headless --replay mania 与相同谱面和 mania_clicks.wav 对账。另使用[只读核对程序](../../../evidence/PROD-MANIA-FEEDBACK/2026-12-29-s4/fix-pages.cpp)链接本次 Linux 主机静态库，输入 Replay，按 NUL 分隔每页，与 Harmony 页面文本逐字符核对。测试程序不随产品打包。

首次普通包测试发现「再练一次」后四项已判完、音频仍在播放时停止，页面显示已结算 4/4，缺少未完成标记。按 §3 修复，Session 单独保留正常 EOF 状态。新增 stoppedAfterLastNote 覆盖提前停止和自然结束。重新构建签名包后，真机提前停止显示「未完成 · 已结算 4/4」，自然结束仍为「已结算 4/4」。Windows 两配置和 Linux sanitizer 均重跑通过。以上六轮长时性能来自该修复前的隔离包，未在修复后重复长时采样。修复涉及局后文本及结束状态，未改逐帧绘制。

### 普通包复测与 AC 对账

[设备页面记录](../../../evidence/PROD-MANIA-FEEDBACK/2026-12-29-s4/device-observations.json)中 injected、cross、gesture 均由平台注入。界面中的真人 Play 表示运行模式，未据此认定真人参与。第一次和第二次双指注入分别在 643.344393 ms 和 1161.940331 ms 起按，均在窗外。改用设备端连续调度两条 uinput 命令后，第 1、3 轨分别在 1037.561143、1039.680362 ms 起按，交叉移动后于 1864.151175 ms 同放。两项均提前 135.848825 ms，另两项点击未命中，见[逐页明细](../../../evidence/PROD-MANIA-FEEDBACK/2026-12-29-s4/gesture-pages.json)。四份普通包样本（演示及三局注入）的得分、完整判定和逐页文本均与主机一致。

| 验收 | 本轮证据 | 状态 |
|---|---|---|
| AC-001 | 资产检查、三种模式、局前说明、重试归零、切换和主机加载失败处理通过。设备未注入资源读取失败 | PASS（已测范围） |
| AC-002 | 主机逐帧检查和设备实测。演示暂停于 1.250 s，0 PERFECT，0 MISS。截图 y=1030、x=74/812/1551/2289 依次为金色、底色、金色、底色 | PASS |
| AC-003 | 各原因主机样例、设备逐页对账、无操作两局开关对照均 4 MISS，开启时各项均无有效输入 | PASS |
| AC-004 | 主机暂停、seek、中断、故障、EOF、重载，设备提前停止、暂停后重建画面再恢复，切换模块后状态归零 | PASS |
| AC-005 | 主机三套回归、双端对账、开关录制和性能见上，120 Hz 未实测到，长时测量使用结算修复前版本 | PASS（已测范围） |
| AC-006 | 缺少同一参与者关闭和开启各一局、实际持有识别及终态解释原话 | BLOCKED |
| AC-007 | 八项判定、非 MOVE 事件、观测缺口见[调查](investigation.md) | PASS |

已恢复普通签名包和原有 session.replay、session-result.json、frame-metrics.json，逐字节核对一致。设备停留 Mania 真人 Play 就绪页，判定反馈开。S4 等待[真人对照](test-plan.md)，未进入 S5。

### 2026-12-29 18:22 起 · 真人对照补录

用户确认关闭、开启各实测一局。读取时当前页面为真人 Play、判定反馈开，291 条输入，迟到和溢出均 0。先备份应用 files，再经普通包「保存 Replay」导出当前局。[核对清单](../../../evidence/PROD-MANIA-FEEDBACK/2026-12-29-human-1822/manifest.json)及[非 MOVE 事件](../../../evidence/PROD-MANIA-FEEDBACK/2026-12-29-human-1822/events.json)记录来源。开关身份取自页面，Replay 本身没有此字段。

开启局 PASS。主机按原谱面、音频和录制回放，分数及四项有序判定相同，Linux 核对程序的四页解释也与[设备结算](../../../evidence/PROD-MANIA-FEEDBACK/2026-12-29-human-1822/on-pages.json)逐字符一致。第 1 轨 #2 DOWN 超过起按窗上界 1.945612 ms，第 2 轨 #39 DOWN 晚 10.876487 ms 命中，第 3 轨 #1 DOWN 晚 49.449050 ms、#282 UP 晚 40.639362 ms 命中，第 4 轨 #283 DOWN 早于窗下界 11.653575 ms。合计 200 分，2 PERFECT、2 MISS。窗外事件仅为同轨观测。

关闭局 BLOCKED。导出前 228 份文件中，默认存档与测试前备份相同，300 分属旧 ReferenceGame。未发现本次关闭局的独立文件或进程日志判定明细。普通包只在手动保存时写固定文件，无法从当前局还原上一局。不计算开关差异，AC-006 仍未通过，等待补充证据。

### 2026-12-29 18:26 · 关闭反馈真人补测

用户确认重新完成关闭局并保存。只读取回[补测 Replay](../../../evidence/PROD-MANIA-FEEDBACK/2026-12-29-human-off-1826/off.replay)和[真机结果](../../../evidence/PROD-MANIA-FEEDBACK/2026-12-29-human-off-1826/off-result.json)。[清单](../../../evidence/PROD-MANIA-FEEDBACK/2026-12-29-human-off-1826/manifest.json)含页面开关、模式和文件摘要。此局晚于已保存的开启局，原未保存局仍无记录。两份录制均为同一四轨谱、Replay v2、规则 1，水位 8 秒。重新执行 hrk_headless --replay mania 和 Linux fix-pages，主机与真机的分数、计数、有序判定全字段一致。关闭局的[逐项解释](../../../evidence/PROD-MANIA-FEEDBACK/2026-12-29-human-off-1826/headless-pages.json)来自离线重建。

| 轨道 | 先前开启局 | 关闭补测局 |
|---|---|---|
| 1 Hold | MISS 起按超窗 | PERFECT 按 −18.613 ms，放 +1.838 ms |
| 2 Tap | PERFECT | MISS，#92 DOWN 在 1437.393612 ms，比窗口下界早 12.606388 ms。#165 UP 落窗，不能替代 DOWN |
| 3 Hold | PERFECT | PERFECT 按 −18.613 ms，放 −7.603 ms |
| 4 Tap | MISS | PERFECT 按 −22.854 ms |
| 合计 | 200 分，2 PERFECT、2 MISS，291 条输入 | 300 分，3 PERFECT、1 MISS，285 条输入 |

两局判定核对 PASS，页面迟到与溢出均 0。每种设置仅一局可核验，无法分离练习和操作差异。未取得查看调试记录前的玩家持有识别和终态解释，AC-006 仍 BLOCKED。停留 S4。

### 2026-12-29 · S5 签收前核查

用户指示“进入S5”。按 §6 与 TASK-008 核查签收条件。[预检清单](../../../evidence/PROD-MANIA-FEEDBACK/2026-12-29-s5-precheck/manifest.json)及[校验和](../../../evidence/PROD-MANIA-FEEDBACK/2026-12-29-s5-precheck/SHA256SUMS)对应三份 S4 清单和 33 份产物。逐项 SHA-256 一致，74 份源码及构建输入、75 份测试与工具输入、规格、设计和本地签名包均与 S4 摘要一致。用 Release hrk_headless --replay mania 和原始四轨谱及 mania_clicks.wav 复核，开启局 200 分、关闭补测局 300 分，八项有序判定与设备记录一致。

预检时 AC-006 仍缺玩家本人对实际持有及判定原因的独立描述。进入阶段的指令已记录，未据此推断体验结果。TASK-008 暂未签收，未发布。

### 2026-12-29 · S5 真人反馈与签收结论

参与者在本会话回复：“由于特效和显示比例，难以看清反馈”。

- TEST-008 记录 1 名参与者，开启和关闭各 1 局可核对。玩家报告反馈辨识困难，未说明具体持有轨道、某项判定的原因或两局设置是否一致。无法统计正确识别及未识别次数。特效和显示比例为玩家指出的影响因素，尚未单独验证各自的影响。
- AC-006 仍为 BLOCKED。两局计分与回放核对结果保留。根据[测试计划](test-plan.md)，待改善可读性后，在同一设备、布局和校准下进行新的真人对照，展示调试信息前记录持有识别与一项终态解释，再与录制对账。
- TASK-008 暂停签收。未修改判定、呈现或既有验收条件，未发布。

### 2026-12-29 · S5 带阻塞项签收

用户随后明确指示“注明阻塞项，然后签收S5阶段”。已先登记 AC-006，再签收 S5 阶段交付物，取代此前暂停阶段签收的决定。见[阶段签收记录](../../../docs/acceptance/v0.1.4fix.md)及[归档清单](../../../evidence/PROD-MANIA-FEEDBACK/2026-12-29-s5/manifest.json)。原始测试结果保留，未重跑产品测试，未更改验收标准。AC-006 和整体验收仍为 BLOCKED，未发布。
