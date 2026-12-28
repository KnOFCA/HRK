# v0.1.3 验证记录

## 2026-12-28 S5 / TASK-008 签收归档

签收人为当前会话用户，原文为“已确认上条消息中提到的开场节拍无对应音符，后续对应关系正常。确认签收并登记我为签收人”。范围为 v0.1.3 AC-001～006。状态为 Approved / Approved / Complete / PASS / Accepted。未发布。

本地验证标签 `refs/tags/validation/PROD-TIMING-CALIBRATION/2026-12-28` 指向 `bbfd36fa7e5615fd7be9b4c767c6ad6e45c053a2`，保留 S1～S4 的实现、规格、测试和证据。S5 未修改运行逻辑、音频或谱面，沿用 S4 真机结果。见[归档清单](../../../evidence/PROD-TIMING-CALIBRATION/2026-12-28-task008/manifest.json)及[治理检查](../../../evidence/PROD-TIMING-CALIBRATION/2026-12-28-task008/sdd.txt)。

复核了 S4 清单中 127 个文件的大小、SHA-256 和压缩轨迹的解压摘要。inputs.zip 中 140 个输入均匹配原始摘要。首次用 Git 导出比对时发现换行转换，改用 git cat-file --batch 读取标签对象，44 个输入仅行尾不同，其余逐字节相同。复现构建时原始字节以 inputs.zip 为准。HDC 日志保留原有行尾空格。

用户在外放、触摸偏移 −34 ms 时反馈开场声早于首个音符。按 packages.json 核对普通签名包摘要后，以 1 ms 窗口检查 short_test.wav，0～7500 ms 每 500 ms 一声。simple_sequence.json 为 120 BPM，四个目标在 500、1000、1500、2000 ms，对应第 2～5 声。首声和余下节拍无对应音符。触摸补偿仅改变输入判定时间。用户确认后续对应正常，尚无物理音画同步测量。静态高刷新率和其他测量限制见 S4。

## 2026-12-28 S4 / TASK-007

用户要求“继续完成v0.1.3 S4，完成后等待”。本阶段仅执行验证。**AC-001～006 PASS**，未签收、未发布。历史阶段的 NotRun 保留为当时状态。基线 f5a3dff 加工作区，见[证据清单](../../../evidence/PROD-TIMING-CALIBRATION/2026-12-28-task007/manifest.json)。清单同目录含输入快照、包哈希、构建时规格与日志。真人包来自 S3，轨迹头规格摘要为 58b09f84…，自动包为 9040946a…，保留不同来源。所有采集的实现摘要均为 5f486a02…，策略均为 v0.1.3-timing。

| 验收 | 复核结果与依据 |
|---|---|
| AC-001 | PASS。TEST-002 已知漂移及异常夹具通过。对 9 份 Play、4 份 AutoPlay 逐段独立复算分类、残差、ppm 和抖动分位数，与工具输出一致 |
| AC-002 | PASS。TEST-003 合成统计通过，真机每项均对账有效、负值及缺失。分布与限制见下表 |
| AC-003 | PASS。TEST-004 主机边界、真人试校、普通包后台中断、手动修改、归零、取消和冷启动默认值通过。试校未进入正式局 Replay |
| AC-004 | PASS。TEST-005、007 边界和开关夹具通过。真机正负补偿与零配置按校正时间逐字节核对 Replay，完整判定和分数一致 |
| AC-005 | PASS。TEST-006 开启提示的 17 个可绘制 DOWN 全部首帧仅提交一次且早于正式接受。9 份轨迹各自固定调度、移除观察记录并反转开关，重现结果相同。绘制故障、撤销和溢出另由主机替身覆盖 |
| AC-006 | PASS。TEST-007、008 四种策略、坏轨迹、核心、架构、时钟故障与热路径通过。双源各 65536 槽，每槽 256 B，预算 34603008 B。运行时和性能门限通过 |

### 真机与时延

DAL-W20，OpenHarmony-7.0.0.130，Debug。[设备步骤](../../../tests/DEVICE.md)中 Play 谱面 8 s。用户反馈外放声音连贯、有效 16 拍、建议 −19 ms。页面两轮均有效 16、窗外 1、重复和漏拍均 0，MAD 分别为 9.1、12.5 ms，第二轮建议 −20 ms。正式局触摸偏移 −20 ms，4 PERFECT、0 MISS、400 分，最多同时一指。双指由自动注入覆盖。未取得真人目视确认或外部光声测量，自动组音频输出未知，未实测切换耳机。

下表时间为毫秒，依次列 P50 / 最大值。各组 DOWN 仅 1～4 次，按最近秩 P95、P99 均等于最大值。B、V 为触摸及画面偏移。峰值指暂存事件数。各行按场景日志定位同名 runId 的 .timing.json，保留全精度和逐段分母。

| 场景 | B/V | 接受/输入 | 峰值 | DOWN | 接收至消费 | 消费至接受 | 接收至提示 |
|---|---|---|---|---|---|---|---|
| 真人 | −20/0 | 26/26 | 7 | 4 | 2.959/12.405 | 53.435/66.583 | 3.766/13.442 |
| on-plain | 0/0 | 624/624 | 16 | 2 | 1.090/6.113 | 31.844/31.845 | 关闭 |
| on-preview | 0/0 | 626/626 | 16 | 2 | 1.524/11.392 | 30.140/30.141 | 2.483/12.352 |
| positive | 61/15 | 620/620 | 16 | 2 | 1.978/7.166 | 16.945/31.126 | 3.291/8.015 |
| negative | −61/−15 | 626/626 | 44 | 2 | 2.591/8.454 | 100.375/100.378 | 3.332/9.195 |
| timer-switch | 0/0 | 1052/1052 | 16 | 2 | 1.532/12.552 | 29.828/29.833 | 2.482/13.502 |
| after-life | 0/0 | 4/4 | 1 | 2 | 5.946/14.199 | 29.936/33.640 | 8.144/15.639 |
| rate | 0/0 | 628/628 | 16 | 2 | 1.456/7.682 | 29.095/29.097 | 2.269/8.496 |
| cancel | 0/0 | 1/2 | 1 | 1 | 12.964/12.964 | 30.209/30.209 | 14.046/14.046 |

原始触摸时间与接收时间同域未证实，19 次均归 unknownClock。结果路径中 6 次命中无可归属图形，13 次未命中。无负间隔、采集丢弃、提示丢弃或残留。cancel 的 CANCEL 切后台后以 inactive_drain 清理。after-life 成功暂停、恢复、seek、切后台、重建及调整 Surface，分 4 段。真人更新 485 次，有效 484、重复 1，残差 −34.913 ms，−4323.615 ppm。首个有效间隔已变化 −35.870 ms，保留启动影响，不能据此推断稳态硬件漂移。

双指滑动各组 activeMode 采样均为 120 Hz，含持有两指时请求切换。真人、after-life、cancel 未取得实时读数。普通包关闭采集，提示关、开分别输入 622、624 条，均 0 分、4 MISS，结尾 HUD 60 FPS，短曲帧窗口未完成，不纳入性能统计。独立注入轮次的输入数量有差异，隔离开关影响以同调度对照为准。普通签名包已恢复，同进程 AutoPlay、Replay、Play 重载后初始计分归零，结束分别 400、300、0 分。

### 性能与复测

64 s AutoPlay，各测 60 s。每轮静态 activeMode 四次均为 60 Hz，未验证持续 90 或 120 Hz。8 轮均得 12400 分，Replay 哈希一致。以下每格按采集开 / 关记录，默认 60 Hz 满足既有门限。

| 请求 Hz | 最低 FPS | 帧间隔 P95 ms | 最大 ms |
|---|---|---|---|
| 30 | 29/29 | 33.2751/33.2606 | 50.4774/50.5922 |
| 60 | 59/59 | 16.6351/16.6376 | 24.4792/27.9201 |
| 90 | 59/59 | 16.6377/16.6333 | 23.6241/28.5178 |
| 120 | 59/59 | 16.6361/16.6376 | 21.5257/25.5236 |

Windows 按 S3 命令重新构建，Debug、Release 各 11/11。WSL Ubuntu-class、GNU 13.3 首次快照遗漏历史夹具，3 项因缺文件失败。用 git ls-files -z 的完整工作区文件重建快照，执行以下命令后 11/11 通过。首轮及复测分别见 linux.log 和 linux-full.log。

```sh
cmake -S . -B build/ci -DHRK_SANITIZE=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build/ci -j4
UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/ci -j2 --output-on-failure
```

按设备步骤运行 check-runtime-device.py --gate、check-timing-device.py 和 check-device-traces.py。复核时将 device 下 .jsonl.gz 解压至同目录再传入轨迹路径。每份 Play 采集原调度重现 100 次，共 900 次。含两份普通包在内的 11 份 Replay 各按 30/60/90/120 Hz 重放 100 次，共 4400 次。逐轮结果见 .verified.json 和 .matrix.log，普通包校验脚本见 scripts/report.py.txt。


## 2026-12-28 S3 / TASK-003～006

用户要求“继续完成v0.1.3 S3，完成后等待”，并回复“批准 S3 规格并登记我为批准人”。基线为 f5a3dff 加当前工作区。实现 Complete，阶段主机验证 PASS，整体验收 NotRun，未签收或发布。没有安装 HAP 或执行 S4 真机验收。

| 任务 | 本阶段验证与实际结果 |
|---|---|
| TASK-003 / TEST-004 | hrk_calibration_tests 检查 PCM 10.5 s、20 拍、匹配窗两侧、11/12/16 个样本、重复与窗外、正负半值、MAD、越界、无效设置、加载失败保留、局内拒绝、时间映射、重试和停滞分支。主机 PASS，ArkTS 和 Native 联合构建通过 |
| TASK-004 / TEST-005 | B、V 各取 −150、0、150 ms，交叉核对显示位置、排序、普通水位相邻 1 ns、跨指同刻、首尾越界、seek、100/150 ms 短曲、EOF 第八次兜底及 ReplayFull。两种非零补偿生成的 Replay 分别在 30/60/90/120 Hz 各重复 100 次，交替本地设置，共 800 次完整判定和分数比对 PASS |
| TASK-005 / TEST-003、006 | 主机渲染替身覆盖同帧短按、同指复用、双指、无法绘制、交换失败重试、首次成功后不重复、迟到撤销、暂停、seek、故障、结束与溢出。各偏移组合开关两组的音频调用、Replay 字节及判定一致。2047、2048、2049 条候选验证留存与独立溢出。Debug 记录槽 256 B，含关联空间估算 33917640 B。百万事件满 Replay 测试未发现热路径新增堆分配 |
| TASK-006 / TEST-007 | hrk_calibration_tests 用新策略导出和原调度重现，拒绝缺配置、混合策略、错误校正、断链、同帧时间不一致、汇总不符。hrk_policy_test、hrk_runtime_trace、hrk_trace_cli 等历史对照 PASS。旧策略和新策略均保留各自的 schema。未实测屏幕显示或声学延迟 |

Windows、Visual Studio 2022。执行 `cmake -S . -B build/host`，分别用 Debug、Release 替换 CONFIG 执行 `cmake --build build/host --config CONFIG --parallel 4` 与 `ctest --test-dir build/host -C CONFIG --output-on-failure -j 3`，最终均 11/11 通过。首次新增用例在 540000002 ns 期望 Ok，实际 LateInput。复核上一帧已推进 1 ns，修正夹具到新水位，保留原比较逻辑。采集构建首次因页面增加同名 clearTimeout 位置而无法唯一定位，改用加载代次声明作定位后复测通过。

Harmony 构建命令如下。Native、普通 HAP、独立采集 HAP 均成功。CMake 提示不识别 OHOS 系统，采集包 Hvigor 提示 entry 模块版本不符合 SemVer。构建通过不证明设备表现。页面取消、确认与归零、输出切换、真实 Surface 重建、触摸域、预览早于接受、帧率与时延分布留待 S4。

```powershell
cmake --build build/harmony-native --parallel 4
python tools/harmony/harmony_build.py --project src/app/harmony --deveco 'D:/ophm/DevEco Studio' --module entry@default --task assembleHap --no-repair-links
python tools/harmony/build-input-capture.py --timing --deveco 'D:/ophm/DevEco Studio'
```

Git Bash 执行 `bash tools/sdd/check.sh` 通过，429 个链接、18 份清单、22 项验证器测试，FAIL=0、BLOCKED=0。`git diff --check` 通过。下表仅记录本地阶段证据，未建立签收快照。采集包脚本报告源输入摘要 5f486a0212f196a4abf309543dadda5377ea0467147bed74483a3cc110eb6fda。

| 路径 | SHA-256 |
|---|---|
| build/s3-Debug-tests.log | EB32067301171143CE27BAC9AC9652CD35A78FB239A8542E95D8E45057D0AAE5 |
| build/s3-Release-tests.log | 3A733B7D488170B87F684A67C2EA7172F7384BECFE542B50A1BBA76E11824202 |
| build/harmony-native/libhrk_entry.so | 3844470749C82259045F78D3C860AB38C664CF34C4658743EE42739564AC149F |
| src/app/harmony/entry/build/default/outputs/default/entry-default-signed.hap | E6EA4E82FF19E0EBCB32E61A57148AA2A5D520C5B98D6C8760A3885A029A7D8A |
| build/capture-i31vqal5/entry/build/default/outputs/default/entry-default-signed.hap | D567FE781EC00A54C25106ED76ED4BA2F4AB2537549C76FB25131E4830A56D7F |

## 2026-12-28 S2 / TASK-002

用户明确回复“批准 S2 规格并登记我为批准人”，含只读 hit 标记。基线 f5a3dff 加当前工作区。Windows，Visual Studio 2022，Node 24.18.0。TEST-002、003 合成部分与零配置对照 PASS。阶段结果不代替 S4 验收。未安装 HAP、未做真机或物理延迟测量。

| 检查 | 命令与结果 |
|---|---|
| 主机 | 分别以 Debug 和 Release 替换 CONFIG 执行 `cmake --build build/host --config CONFIG --parallel 4` 和 `ctest --test-dir build/host -C CONFIG --output-on-failure -j 3`。变更前 Release 9/9，最终两种配置均 10/10，含架构与历史轨迹回归 |
| TEST-002 | hrk_timing_trace 合成 10 s 段实得 0、+100、−100 ppm。异常段 7 对，失败、重复、host 非递增、song 回退各 1，3 个有效点含 1 次停滞。单点无漂移，暂停恢复后导出两段各 4、2 点。大时间戳相差 1 ns 可区分 |
| TEST-003 | 五个区间各 100 个等差样本均得 P50/P95/P99/max 为 50/95/99/100 ms。覆盖未知时间域、负值、丢失、拒绝、清理、失败重试、同指复用和空集。绘制时刻仅用合成数据。导出轨迹的三个 DOWN 各有一次命中无可见结果、未命中和迟到拒绝 |
| 默认对照 | 关闭采集、runtime 和 timing 三组脚本化调度的音频调用、Replay 字节、完整判定、分数和拒绝数相同。两种采集策略的输入决策及查询逐项相同。Release 槽 256 B，含关联空间估算 33884624 B，低于 34603008 B。hrk_runtime_trace 两种策略各验证 65536 槽刚满仍完整，多一条标记不完整且丢 1 |
| Harmony | `cmake --build build/harmony-native --parallel 4` 链接 libhrk_entry.so 成功，CMake 重配置提示未知系统 OHOS。采集脚本 --help 列出 --timing |
| 治理 | Git Bash 执行 `bash tools/sdd/check.sh` 通过，419 链接无失效、18 清单无失败、22 项验证器通过。`git diff --check` 通过，Git 提示部分工作区文件将转换为 CRLF |

首次 hrk_timing_trace 在 end 断言失败。夹具最后一个 sampleSong 仅到 D，未达到原 EOF 余量。改为 position=D、sampleSong=D+40 ms 后复测通过，未改动 EOF 逻辑。

本地阶段证据 SHA-256 如下。build 目录不入库，时间戳和测试时长随运行变化，未建立签收快照。

| 路径 | SHA-256 |
|---|---|
| build/timing-s2-Debug-tests.log | 830439B61996C01265F184776BF6A86087406D65B2901E4E55F7F0C36E60BE60 |
| build/timing-s2-Release-tests.log | B9B4E19DBC523A872EF8B468E630CEF5879F3E0F95B47E147FA6CA0A29287063 |
| build/host/timing-krqqt9/timing.jsonl | 03F2FEBAF14AA52DE6B04D2A0BFDD8A30E15BA15B385C4A4D83DC077613FE9F3 |
| build/harmony-native/libhrk_entry.so | 65106E917FB89FF2F7D014D41F6EE4A2C1551C1A22556BF0236D43C8386DE2EC |
| tools/input-trace/timing.mjs | 98F885876D02370DC18F91CCFD1E7AD7BE8687A6EB61594AA51395AA484DD14F |

## 2026-12-28 S1 / TASK-001

用户要求“按项目驱动分阶段完成v0.1.3迭代，每阶段后等待”。本阶段仅审查及定稿。基线为 f5a3dff 加工作区已有规划文档。规格 Reviewed，实施审批 Pending。产品 AC 保持 NotRun。

TEST-001 静态评审 PASS。对照 [ClockMapper](../../../src/kernel/time/time.cpp)、[Session](../../../src/kernel/gameplay/session.cpp)、[平台后端](../../../src/platform/harmony/backend.cpp)、[轨迹导出](../../../src/kernel/diagnostics/input_trace.cpp)及[既有测试](../../../tests/input_trace_tests.cpp)，按[测试计划](test-plan.md)核对以下预期。

- REQ-001、002 只取显式采样，10 s 内多 1 ms 为 +100 ppm。交换成功可作为软件边界，现有代码未记录返回值，设备时域仍待实测。
- REQ-003、004 首个采样拍为 2.5 s，末拍为 10 s。m=1000 ms、W=0，B=+150/−150 ms 时 t 分别为 850/1150 ms，常规到期为 1040/1190 ms。W=850 ms 时前者已到期。t 超曲长与超内核上限分开处理。
- REQ-005、006 提示与判定独立。双源 2×65536×256 B 加 1 MiB 为 34603008 B。四种策略按名称隔离。容量、历史重现和设备表现仍需动态验证。

Windows / Git Bash 执行 `bash tools/sdd/check.sh`。首次 FAIL，C9 缺三项工作流术语，C2 存在反向设计引用。补齐阶段定义和门禁，移除反向引用后复测 PASS。共检查 411 条链接、18 份证据清单，验证器测试 22/22 通过，最终 FAIL=0、BLOCKED=0。`git diff --check` 对已跟踪文件通过。以上仅验证文档与治理工具，未构建或运行产品。

## 初始规划

2026-12-28 仅编写规划文档并更新路线图。参考提交 `f5a3dff` 为 [v0.1.2 签收归档](../runtime-reliability/validation.md)。该版本的测试数据仅供后续对照。本轮未实施、未构建、未运行测试或自动文档检查，无产品验证结论、签收或发布记录。

| 验收 | 待记录证据 | 状态 |
|---|---|---|
| AC-001 | 采样对、异常分类与漂移复算 | NotRun |
| AC-002 | 事件关联、延迟分布与缺失原因 | NotRun |
| AC-003 | 试校样本、建议、设置和中断恢复 | NotRun |
| AC-004 | 水位、首尾边界、零配置与 Replay 对照 | NotRun |
| AC-005 | 提示首帧、撤销与判定隔离 | NotRun |
| AC-006 | 轨迹兼容、主机和设备回归、性能及预算 | NotRun |

后续按[测试计划](test-plan.md)逐次记录版本、环境、命令或操作、预期与实际、失败和复测、证据路径与哈希。报告区分软件提交和物理测量，保留设备限制。状态以[规格](spec.md)为准。
