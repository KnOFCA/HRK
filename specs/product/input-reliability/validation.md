# HRK v0.1.1 验证记录

对应 [规格](spec.md) 与 [测试计划](test-plan.md)。

## 当前状态

2026-12-27 **TASK-008 / S6 PASS，v0.1.1 Accepted**。当前会话用户明确回复“确认签收v0.1.1，继续完成task008”。本次签收覆盖输入可靠性迭代，未对外发布。下文 TASK-001～007 的未签收、未提交等描述保留各阶段当时的状态。

验证标签 `refs/tags/validation/PROD-INPUT-RELIABILITY/2026-12-27` 指向 `ad11a34508fc130c65b59a63825c0b13b4833add`，保存签收前的实现、测试及证据。[S6 总清单](../../../evidence/PROD-INPUT-RELIABILITY/2026-12-27-task008/manifest.json) 索引六份历史清单。TASK-005 为设计评审，证据见本文件的 TASK-005 章节和 TASK-006 对照。归档检查覆盖 230 个历史产物的 SHA-256 及 TASK-007 的 85 个版本文件。代码与测试在签收阶段没有改动。

| 验收项 | 关闭依据 | 工作项 |
|---|---|---|
| AC-001 PASS | TASK-002 采集、终态对账、容量和失败路径，TASK-003 补充严格解析 | LI-002 DONE |
| AC-002 PASS | TASK-004 真人样本定位 25 次跨批次逆序和 1 次映射倒序，保留完整原件及最小对照 | LI-001 DONE |
| AC-003 PASS | TASK-004 对比原始输入、接受序列、完整判定和各边界触点 | LI-003 DONE |
| AC-004 PASS | TASK-005 冻结预期，TASK-006 复现旧策略 26 次拒绝，新策略接受 1175/1175 | LI-004 DONE |
| AC-005 PASS | TASK-007 原调度及四档 Replay 各重复 100 次，全序列一致 | LI-004 DONE |
| AC-006 PASS | TASK-007 真人、自动注入、生命周期、设备性能与 Linux sanitizer，S6 完成归档 | LI-004 DONE |

签收限制沿用 §4.9～4.10。迟于已提交水位的输入仍可拒绝，反馈可能延后。密集滑动结束有 4 个未转交 MOVE，严格重放保留。设备 CANCEL 在暂停后清理，播放中接受 CANCEL 由主机测试覆盖。触摸中实测 120 Hz，静态基线为 60 Hz。未对历史 17/3 次拒绝追加推断。

归档时默认 Git 空白检查将七份 `.verified.json` 的 CRLF 报为行尾空白。仓库要求按字节保留 evidence，按 CRLF 行尾检查通过，原件及历史哈希未改动。

S6 文档门禁 `bash tools/sdd/check.sh` PASS，10 份 manifest 的版本追溯检查通过，验证器自测 22/22、必需输入 43/43、三领域模板演练通过，FAIL=0、BLOCKED=0。见[执行日志](../../../evidence/PROD-INPUT-RELIABILITY/2026-12-27-task008/sdd.txt)。

## TASK-007 回归记录

2026-12-27 TASK-007 / S5 **PASS**。用户要求“继续完成task007”并确认三轮真人操作均已保存。执行 Agent 对照 REQ-005、AC-005/006 和 TEST-006～008 核验。实施与验证完成，尚未签收。LI-004 及整体验收归档留给 TASK-008。

[本轮 manifest](../../../evidence/PROD-INPUT-RELIABILITY/2026-12-27-task007/manifest.json) 关联输入、源文件、签名包摘要和日志。以 v0.1.0 加 workspace-delta 重建主机源码，TASK-004 原件由 ae75211 提供。设备包使用构建当时的规格快照，收尾仅更新状态与授权。没有用旧 commit 代替未提交源码版本。

### TEST-006 / AC-005 PASS

- Windows MSVC Release 执行 `cmake --build build/host --config Release --parallel 4`、`ctest --test-dir build/host -C Release -j 2 -V`，7/7 PASS。核心 94 项，采集与重排 38 项，CLI 128 项，含固定 Replay、架构、分配及跨策略对照。
- 对[七轮 Play](../../../evidence/PROD-INPUT-RELIABILITY/2026-12-27-task007/play/summary.json) 和旧策略 human-1798346647265 分别执行 `python tools/check-device-traces.py --jobs 4 <jsonl...>`（旧轨迹 jobs=3）。每轮原始轨迹按记录调度独立重放 100 次，核对全部决策、边界、pending、判定与得分。旧版稳定复现原 26 个 LateInput。新七轮拒绝、两级队列溢出及诊断丢失均为 0。
- 逐条核对 accepted 的二进制编码。hrk_headless 与每轮设备完整 JSON 一致。hrk_replay_matrix 对这些 Replay 和仓库旧 mixed.replay 分别按 30/60/90/120 Hz **每档 100 次**核对全部有序判定、目标/输入时间、误差与计分。未用回放一致性推断任意到达调度都不迟到。

### TEST-007 / AC-006 真机

DAL-W20，OpenHarmony 7.0.0.130，签名 Debug HAP。使用 `python tools/harmony/build-input-capture.py --deveco "D:/ophm/DevEco Studio"` 分别构建真人、注入及基线包，HDC 安装并启动 com.hrk.reference / EntryAbility。采集时刷新率字段为 null，实际模式及帧间隔另行测量。各轮均 complete=true，最终 update 的活跃集为空。

| runId | 场景 | 接受 / 清理 / pending | 结果 |
|---|---|---|---|
| human-1798348293392 | 单指 | 117 / 0 / 0 | 14 次按下与释放，3 PERFECT、1 MISS，300 分 |
| human-1798348327966 | 双指 | 1021 / 111 / 0 | 两 ID 同时活跃，12 DOWN、997 MOVE、12 UP 接受，111 次 inactive_drain，100 分 |
| human-1798348361234 | 双指密集滑动至 EOF | 3591 / 44 / 4 | 3589 MOVE 接受，20 次 lifecycle_clear、24 次 inactive_drain，100 分。#3636～3639 是冻结前仅完成平台入队的 MOVE，重放保留。没有记录到 UP，结束清理不能当作手指释放 |
| injected-1798348806627 | 生命周期 | 4 / 0 / 0 | 暂停、恢复、seek、后台、回前台保持暂停，Surface 销毁/重建、调整尺寸、恢复均完成。前后两组 DOWN/UP 在不同 epoch，后台返回与重建均停在 4.305 s |
| injected-1798348840614 | 请求 120 Hz 并双指滑动 | 632 / 0 / 0 | request_120hz 返回 Ok，触摸中 RenderService 实测 120 Hz，752 次 update 中相邻间隔有 525 个在 7.5～9.5 ms，结束回到 60 Hz |
| injected-1798348858618 | 按住切后台 | 1 / 1 / 0 | 设备实际送达 CANCEL，暂停后按 inactive_drain 清理。暂停已清空触点，未合成 UP |
| injected-1798348893168 | 父层竞争手势补测 | 111 / 0 / 0 | 真机产生 DOWN、109 MOVE 和 UP。此轮未触发 CANCEL，播放中接受 CANCEL 的语义由主机 REORDER-TIES-AND-RELEASE 验证 |

### TEST-008 / AC-006 性能与回归

性能按 v0.1.0 AutoPlay 基线准备 3 秒，四轮均完整，保留全部 60 个每秒桶和慢帧。四份 Replay 字节一致，Headless 与设备均为 124 PERFECT、0 MISS。开启采集的两份轨迹通过 hrk_trace validate，captureDropped=0。请求 120 Hz 的静态基线中，四次系统采样均为 60 Hz，不能据此声称持续运行在 120 Hz。高刷覆盖见上表触摸轮。

| 采集 | 请求 Hz | 间隔数 | p95 ms | 最低 FPS | 最大间隔 ms |
|---|---:|---:|---:|---:|---:|
| 关 | 60 | 3599 | 16.6319 | 52 | 149.681 |
| 开 | 60 | 3602 | 16.6338 | 55 | 99.7595 |
| 关 | 120 | 3599 | 16.6389 | 52 | 149.684 |
| 开 | 120 | 3599 | 16.6327 | 52 | 149.629 |

Linux WSL Ubuntu-class 使用 `cmake -S . -B build/ci -DHRK_SANITIZE=ON -DCMAKE_BUILD_TYPE=Debug`、`cmake --build build/ci -j4`、`ctest --test-dir build/ci --output-on-failure`，ASan/UBSan 7/7 PASS。首次在 Windows 挂载目录构建有时钟偏差警告，改用 Linux 临时目录解包源码后全新构建复测通过。WSL 提示 G 盘挂载失败，测试输入来自 D 盘。首次新增矩阵编译缺少 readFile 声明，改为包含 trace.h 后通过。设备测试结束后已将测试平板装回本轮真人采集包。

Windows Debug 复测 `cmake --build build/host --config Debug --parallel 4`、`ctest --test-dir build/host -C Debug -j 2 --output-on-failure` 7/7 PASS。文档门禁 `bash tools/sdd/check.sh` 和 `git diff --check` PASS，9 份 manifest 校验通过，必需输入 43/43，FAIL=0、BLOCKED=0。

## TASK-006 修复记录

2026-12-27 TASK-006 / AC-004 **PASS**。用户要求“继续完成task006”。执行 Agent 复核 §4.9～4.10、设计 §9～10 和 TEST-005。已完成 Session、后端、采集、工具及主机回归。验证版本为 ae75211 工作区加本次改动，重建方式和产物哈希见 [manifest](../../../evidence/PROD-INPUT-RELIABILITY/2026-12-27-task006/manifest.json)。未创建新提交，v0.1.0 仅为重建基线。

| 命令或用例 | 结果 |
|---|---|
| `cmake --build build/host --config Release --parallel 4`，`ctest --test-dir build/host -C Release -j 2 -V` | PASS 6/6。核心 94 项、采集与重排 38 项、39 份导出检查、CLI 128 项，含架构、固定 Replay 和跨策略对照 |
| `cmake --build build/host --config Debug --parallel 4`，`ctest --test-dir build/host -C Debug -j 2 --output-on-failure` | MSVC Debug PASS 6/6 |
| `cmake --build build/gcc-make --parallel 4`，`ctest --test-dir build/gcc-make -j 2 --output-on-failure` | MinGW GCC PASS 6/6 |
| `cmake --build build/harmony-native --parallel 4` | Harmony Native PASS，链接 libhrk_entry.so |
| TEST-005 | PASS。水位 ±1 ns、同批/跨批/跨帧、稳定同时间、重复 DOWN、迟交释放与 DOWN、未来项及采样变化、暂停/重锚、容量、ReplayFull、EOF 阈值和故障均符合预期。新路径热循环分配计数未增加，分配失败可重试 |
| TEST-006 主机子集 | PASS。REG-REORDER-REPLAY 序列化往返和 30/60/90/120 Hz 完整判定相同，旧固定 Replay 回归通过。两份归档真人输入分别核验旧版完整结果、派生新策略及派生记录严格重放 |

密集滑动 human-1798346647265 的旧结果为 1149 接受、26 MOVE 迟拒。新结果 1175 全接受，提交序列与 S4 的 SHA-256 完全一致，逐帧活跃集符合已提交事件。四个 MISS 误差均 +50000001 ns，0 分，最大映射到提交歌曲时间差 50051719 ns。human-1798346680120 接受 47 个，EOF 活跃集从 [0] 变为空，判定与得分未变。均使用 TASK-004 的既有设备数据，未重新测量墙钟或设备反馈。

残余边界：早于帧初水位仍 LateInput，早于 epoch 仍 StaleInput。迟到释放不修改活跃集，后续有效释放或生命周期清理才移除。满队列、重排留存不足和 ReplayFull 分别结账，超出 D 或控制中断清理未提交项，EOF 采样超限仍报告 BackendFailure。本轮未发现未处理 P0。100 次矩阵、新包真机、Linux sanitizer 及设备性能仍属 TASK-007，AC-005/006 和 LI-004 尚未关闭。

文档检查 `bash tools/sdd/check.sh` 和 `git diff --check` PASS。8 份 manifest 校验通过，必需输入 43/43，FAIL=0、BLOCKED=0。

## TASK-005 评审记录

2026-12-27 TASK-005 / S4 **PASS（规格、设计与 TEST-005 预期审查）**。授权为当前会话用户要求完成 v0.1.1 task005。执行 Agent 对照基线 ae75211 的 Session、ClockMapper、FixedQueue、PointerState、ReferenceGame、Replay 校验和诊断工具，复核 §8 三组未决项。requirements_version=4。实现与 AC-004～006 仍 NotRun，LI-004 未关闭。

离线推演用 Node.js 的 zlib.gunzipSync 读取 [第三轮原件](../../../evidence/PROD-INPUT-RELIABILITY/2026-12-27-task004/device/human-1798346647265.jsonl.gz)。按文件顺序取 stage=map，以映射时间与前帧水位比较，稳定排序留存项，每个 update end 提交至 max(W, songNow−G)，末帧 486 提交至 D。旧路径唯一暂存 #524 之后的 #525 到下一帧才转交，不存在同帧被阻塞而需重新估算映射的后继项。

- 试算 20 ms 仍拒绝 #735，25 ms 和 40 ms 均无拒绝。选择已有设备余量以保持超时边界。40 ms 下排序前最多 27 条，从 map 到提交的 songNow 最大差 50051719 ns，结束活跃集为空。
- 1175 个预期提交按顺序将十进制 eventSequence@updateSequence 用英文逗号连接，无空格或换行，UTF-8 SHA-256 为 `734159b7ebc617e4bc004f86a6a069c67aeeb28822a72dc5cbf9693820ec083c`。此为固定映射的预期，未运行新 Session 或测设备延迟。
- TEST-005 文档审查覆盖水位、批次、采样、重复、迟到释放、容量、epoch、EOF 和策略兼容。实际夹具执行、实时性及设备回归留给 TASK-006/007。

- 文档验证：`bash tools/sdd/check.sh` PASS，必需输入 43/43、三领域模板演练通过，FAIL=0、BLOCKED=0。`git diff --check` PASS。

## TASK-004 调查记录

2026-12-27 TASK-004 **PASS**。用户要求完成本任务并连接真机。执行 Agent 复核 REQ-002/003 和 S3，沿用原判定与 40 ms 设备余量。未进入 S4。

- `cmake --build build/host --config Debug` 和 `ctest --test-dir build/host -C Debug -V --output-on-failure` PASS，5/5。采集 29 项、34 个导出文件，CLI 116 项。TEST-003 既有五组对照和 TEST-004 四组合成实验通过，见[调查报告](root-cause.md) §3。
- 对八份 impact 轨迹分别用 hrk_trace replay 重放，并对 impact-2-late 执行 minimize --event 2。原始文件、结果、最小化步骤、共用 WAV（gzip）、命令日志和源码差异见 [manifest](../../../evidence/PROD-INPUT-RELIABILITY/2026-12-27-task004/manifest.json)。基线为 v0.1.0 加差异，测试源码含本轮工作区修改。
- `python tools/harmony/build-input-capture.py --deveco "D:/ophm/DevEco Studio"` 首次遇到 ArkTS 类型收窄编译错误，调整调试页面生成后签名构建 PASS。HAP SHA-256 为 `f4538d4981b96d4e69bc482f28b6b11e30a1de912c8120c1e5dac04f523421b8`。
- TEST-007 设备 DAL-W20，OpenHarmony-7.0.0.130，HDC 已连接。`hdc install entry-default-signed.hap` 返回 9568423，用户更新签名后重建，安装启动成功。实际刷新率未测，保留 null。

- 真人包 SHA-256 `320a066dd4fd81ebc5c26bdc4ef5a59857ccca740757656f7bb1c7f4a161d0dd`，用户确认三轮已保存。另有一轮额外文件。自动包追加 `--injected`，SHA-256 `4cc935590b957087cb83a7022d83f95c99d69f5be9a44699b0908b3d1a775b39`。分别用 hdc install 和 hdc shell aa start -b com.hrk.reference -a EntryAbility。自动轮执行 controls/task004-life.py，暂停、恢复、seek、后台返回保持暂停、Surface 重建及调整尺寸后恢复，注入 DOWN/UP，至 EOF 导出。
- `hdc file recv -b com.hrk.reference /data/storage/el2/base/haps/entry/files build/task004-device` 取回文件。`cmake --build build/host --config Release --target hrk_trace` 后对五轮执行 [CLI](../../../tests/INPUT_TRACE.md) replay 和 Debug hrk_headless。逐项核对接受序列二进制、原调度输出、设备 JSON 和 Headless 判定，5/5 PASS。4 轮 human 共 1331 个事件，1305 接受。自动轮 2 个事件独立核算。TEST-007 本次调查范围通过，未验证修复后行为、性能或设备 CANCEL。
- 归档目录 device 下 .jsonl.gz 为原始轨迹，.out.gz 为原调度结果，.head 为 Headless 输出，.json 为设备结果。解压 gzip 后使用同目录素材。controls 下保存合成对照、最小化和实验源码。将 experiment.cpp 与 CMakeLists.txt 置于 build/task004-exp，按主机命令配置该目录并构建 Release，向 exp.exe 依次传入第三轮轨迹、谱面、WAV 和空输出目录。实验先重放原始数据，再生成对照并严格重放。逐事件核验见 audit.py，源文件目录使用本次工作区布局。
- S3 PASS，LI-001/003 关闭。未观察到本轮真人拒绝导致的判定或活跃触点变化。合成异常不替代真人结论。完整 SDD 检查及 git diff --check PASS。采集时规格快照见 capture-spec.md.gz，归档后仅更新 S3 状态与导航。未执行 AC-005 要求的全矩阵或 AC-006 性能回归，版本仍 NotAccepted。

## 历史进度

2026-09-21：TASK-001～003 的调查契约、采集和离线工具完成；TASK-002/AC-001 与 TASK-003 工具测试 PASS。整体 Implementation=InProgress，真人根因及剩余验收未完成，Release=NotAccepted；未将部分验收写为整轮 PASS。

2026-09-20 的文档草案按当时授权未进行编码和测试。2026-09-21 用户要求完成 TASK-001，本次完成调查契约、设计和测试映射审查，并运行文档治理检查；没有进行产品构建、输入采集、主机产品测试、真机或性能验证。文档检查不构成功能 AC 验收。

## TASK-001 审查与文档验证

授权证据：当前会话用户“完成`v0.1.1` task001”；范围解释见 spec §1。审查者为执行 Agent，不代签产品负责人；审查覆盖当前源码基线 `06df6030df54a2b81d8e26d7f33148d880280f61`，未修改产品源代码。

| 审查项 | 依据与结果 |
|---|---|
| 清晰性与数据契约 | PASS：spec §4.4/4.5 定义严格字段形状、数值/空值、枚举、关联和唯一终态；正文为唯一事实源 |
| 资源与失败路径 | PASS（文档审查）：spec §4.6 定义容量预算、满/分配失败、冻结超时、导出失败重试；实际容量及热路径性能留给实现测试 |
| 并发与生命周期 | PASS（文档审查）：按实际 touched/frame/control 关系明确槽提交、在途写者与冻结所有权，不将 SPSC 当多写者队列；不支持的并发明确不完整 |
| 重现完整性 | PASS（文档审查）：spec §4.7 覆盖公共 position/clockSample 查询、poll 可见顺序、控制清理、pending 原映射及歧义拒绝 |
| 接口、错误与测试映射 | PASS（文档审查）：spec §4.8 定义未来 CLI，TEST-001/002/003 增补边界；TEST-009 对应 S1 文档门禁 |
| 兼容性、范围与授权 | PASS（文档审查）：保留原队列容量、水位/判定/Replay；未批准 S4 策略，TASK-002～008 未启动 |

治理检查命令、退出码、日志和文档快照登记在 `evidence/PROD-INPUT-RELIABILITY/2026-09-21-task001/manifest.json`。该目录仅证明 S1 文档检查，不能作为任何 AC 的产品运行证据。

执行环境：Windows PowerShell、Git for Windows Bash、Node.js v24.18.0。实际命令为 `& 'C:/Program Files/Git/bin/bash.exe' -lc 'bash tools/sdd/check.sh'`，最终退出码 0：SDD lint、Markdown 链接、证据来源检查、22/22 验证器自测、43/43 必需输入和三领域模板演练全部 PASS，FAIL=0、BLOCKED=0。`git diff --check` 退出码 0。

过程记录：直接启动 Bash 的两次尝试因未加载 Git Bash 环境、找不到 dirname 退出 1；改为 login shell 后恢复。首次完整检查发现 Approved 必须匹配 Approved 的 spec_status，且需明确 Workflow Step 定义；修正规格后全量检查通过。未修改或放宽验证器。归档保留失败与成功日志，不把已解决问题记为当前 BLOCKED。

## 验收进度

| 验收标准 | 状态 | 说明 |
|---|---|---|
| PROD-INPUT-RELIABILITY-AC-001 | PASS | TASK-002：四 phase、终态对账、队列/诊断满、缺关联与导出失败；主机测试及 Native 构建，证据见下文 |
| PROD-INPUT-RELIABILITY-AC-002 | PASS | TASK-004，25 个跨批次倒序及 1 个采样变化，详见报告 §4 |
| PROD-INPUT-RELIABILITY-AC-003 | PASS | TASK-004，完整判定与触点对照见报告 §3～4 |
| PROD-INPUT-RELIABILITY-AC-004 | NotRun | 修复策略尚待调查与评审 |
| PROD-INPUT-RELIABILITY-AC-005 | NotRun | 尚未完成修复后的全矩阵回归 |
| PROD-INPUT-RELIABILITY-AC-006 | NotRun | 尚未完成修复后的真机与性能回归 |

## 后续证据登记

真实执行后按spec §7登记运行环境、实际命令/退出码、版本引用、哈希、逐AC结果及失败分类。记录历史结果时必须标记来源，不将v0.1.0的92项测试或真人17/3次LateInput写成本轮结果。

根因与影响见 [调查报告](root-cause.md)，TASK-004 调查已完成，行为修复仍待 S4。

## TASK-002 实现与验证（2026-09-21）

授权：当前会话用户“完成`v0.1.1` task002”，随后要求继续完成项目。范围为 REQ-001 采集、TEST-001/002 的采集部分及回归；S4 行为修复未获批准。执行 Agent 审查了新增既有命令观测枚举和空 poll 边界，requirements_version=3；未修改游戏输入策略。

结果：**PASS（TASK-002/AC-001）**。实际实现为固定容量 InputTrace、内部 envelope、Session 分支/时钟观测、Harmony 回调与控制接入、冻结和离线导出。说明见 [design](design.md) §7；使用入口见 [INPUT_TRACE](../../../tests/INPUT_TRACE.md)。

| 验证 | 实际结果 |
|---|---|
| `cmake --build build/host --config Debug` | PASS，MSVC /W4 /WX，最终编译无 warning |
| `cmake --build build/harmony-native` | PASS，Harmony arm64-v8a Native 库链接通过；Clang -Werror，无源码 warning。CMake 打印既有 OHOS 平台识别提示，不影响构建 |
| `ctest --test-dir build/host -C Debug --output-on-failure` | PASS，4/4：既有核心、输入轨迹、架构和固定 Headless Replay |
| TEST-001 | PASS：四 phase 的接受/拒绝/清空/pending，跨 update 保留首次消费和映射、epoch、pointer 边界、公共时钟调用与失败 |
| TEST-002 采集范围 | PASS：专用 C++ 测试共 27 项；覆盖容量、失败重试、并发存储、冻结超时/提交/销毁、溢出及计数、缺关联、EOF/ReplayFull、诊断开关与游戏结果一致 |
| JSONL 导出独立检查 | PASS：16 个文件的精确字段、64 位字符串、null、原始字段一致性、action/query 顺序、sample/control 关联及 summary 对账 |
| 内存和热路径 | PASS：记录槽 240 bytes；该运行采集对象加实际分配为 31,525,232 bytes，begin 实测分配 31,523,168 bytes；加两个队列关联等仍低于 33 MiB。受测 submit/poll/update/pause 的新增堆分配为 0 |

证据目录：`evidence/PROD-INPUT-RELIABILITY/2026-09-21-task002/`，manifest 登记真实命令/退出码、日志、规格/源码/验证器哈希、合成 Chart/WAV 与代表性轨迹。当前实现没有创建 Git 提交；稳定 `refs/tags/v0.1.0` 加精确字节的 workspace-delta 用于重建被验证版本，不把旧 tag 冒充实现版本。容量压力轨迹在 build 保留，通过测试日志及源代码可重新生成。

已解决的过程问题：首次 MSVC 构建被沙箱阻止读取 Windows SDK，使用已授权的沙箱外构建后恢复；严格编译发现测试局部变量遮蔽以及 getenv 的 MSVC 警告，均已修正。首次独立导出检查发现空 poll 消耗 action 序号，已在实际转交时才分配；没有放宽检查。保留最终测试日志和可用的失败构建日志。

范围限制：TEST-002 的外部文件解析拒绝、TASK-003 CLI/RecordedAudioBackend 尚未实现；本轮未执行真机、HAP 安装、Linux sanitizer 或设备性能测量，这些后续任务不标 PASS。AC-002～006 仍 NotRun，不把合成 fixture 的 complete=true 当成真人根因证据。LI-002 按 AC-001 关闭采集能力；真人原因及影响继续留在 TASK-004。

文档门禁：`& 'C:/Program Files/Git/bin/bash.exe' -lc 'bash tools/sdd/check.sh'` 退出 0；SDD lint、Markdown 链接、provenance、22/22 验证器测试、43/43 必需输入、三领域模板演练均 PASS，FAIL=0、BLOCKED=0。

收尾记录：一次测试启动早于主机构建完全结束，Windows 链接器因可执行文件占用报 LNK1168；等待测试进程结束后顺序重建成功，再执行最终回归。该已解决失败日志单独保留，不作为最终构建结果。

## TASK-003 实现与验证（2026-09-21）

授权：用户要求“完成`v0.1.1` task003并提交已完成的工作”。执行 Agent 对照 §4.3/4.7/4.8 审查后实现调查工具，未修改水位、输入提交策略、命中窗口或 Replay 格式；S4 未通过，未实施行为修复。

结果：**PASS（TASK-003，TEST-003 与 TEST-002 外部解析范围）**。

| 验证 | 实际结果 |
|---|---|
| `cmake --build build/host --config Debug` | PASS，MSVC /W4 /WX |
| `ctest --test-dir build/host -C Debug --output-on-failure` | PASS，5/5：核心、采集、CLI、架构、固定 Headless Replay |
| 采集夹具生成 | 28/28 C++ 测试；独立检查 26 个 JSONL，新增五组 original/control 合成轨迹 |
| `hrk_trace_cli` | 100 项检查 PASS：严格解析、完整文件重放、查询/调度拒绝、哈希、差异、最小化及 I/O/不覆盖失败路径 |
| Clang 19 严格语法检查 | PASS，使用 VS 2022 的 MSVC 14.44 头文件；命令见 manifest |
| 最小化与对照 | PASS：批内逆序 event 2 的 before_watermark 拒绝可重放；删除无关 status action 后保留原事件号、依赖和目标分支；派生夹具可再次重放 |

证据目录为 `evidence/PROD-INPUT-RELIABILITY/2026-09-21-task003/`。manifest 保存实际命令、源码/规格/设计/验证器哈希、CTest 日志、五组合成轨迹/完整结果/差异和最小夹具。以稳定 `refs/tags/v0.1.0` 加字节级 workspace-delta 重建验证源；该旧 tag 仅作重建基线，不冒充新实现版本。本次提交同时包含先前 TASK-001/002 已完成且尚未提交的工作。

过程问题：沙箱一度阻止 MSBuild 读取 Windows SDK，沙箱外构建恢复；额外 Clang 检查默认误选 VS 18 新版 STL，显式选择与 Clang 19 匹配的 VS 2022 头文件后通过。最初队列重放未纳入队列满对前驱可见性的约束，现已修正并由 queues.jsonl 回归；未放宽校验。最小化测试补充了可删除的无关查询，以验证实际删减，而非仅输出原文件。

限制：工具按已记录的队列可见性建立等价调度，不能恢复没有记录的跨线程物理时序；约束无法满足时报 TraceScheduleAmbiguous。合成对照仅证明当前机制与工具，不将其归因为历史真人 17/3 次 LateInput。TASK-004～008、AC-002～006、真机、Linux sanitizer 和设备性能仍未验收。

文档治理：完整 `bash tools/sdd/check.sh` PASS（22/22 验证器自测、43/43 必需输入、三领域模板演练，FAIL=0、BLOCKED=0），`git diff --check` PASS。

## 2026-09-22 CI 失败调查

用户进一步授权检查并修复 GitHub Actions。远端最新失败为 [run 35516590462](https://github.com/KnOFCA/HRK/actions/runs/35516590462)，对应规划提交 `06df6030df54a2b81d8e26d7f33148d880280f61`；其构建和 sanitizer 测试成功，SDD 步骤失败，尚未包含本地 TASK-001～003 的实现。

从该 commit 的 Git archive 在隔离目录执行原 lint，唯一失败为 `C9-terminology`：规格未定义 `Workflow Step`。TASK-001 已补齐该定义，本次将它与已完成工作正式提交；不放宽验证器。新证据使用稳定 tag，CI checkout 同时改为获取完整历史与 tags，以满足既有 provenance 门禁。GitHub 作业原始日志 API 返回 403，因此具体 C9 根因来自精确提交的本地复现，不能声称已下载远端完整日志。

后续远端 [run 35697281551](https://github.com/KnOFCA/HRK/actions/runs/35697281551) 的编译注解确认 GCC `-Wmisleading-indentation` 失败：采集器 3 处、采集测试 2 处将独立语句写在同一行。本地 GCC 14.2 严格语法检查复现并修复；只拆分语句，不修改控制流、不关闭 `-Werror`。`cmake -S . -B build/gcc-make -G "MinGW Makefiles" -DCMAKE_CXX_COMPILER=D:/ForCMake/LLVM/bin/g++.exe -DCMAKE_BUILD_TYPE=Debug`、`cmake --build build/gcc-make -j 4` 通过。增加 CI 构建错误注解，保留原退出码，以便后续直接读取诊断。

修复后 `ctest --test-dir build/gcc-make --output-on-failure` 5/5 PASS（14.47 秒），完整 SDD 检查再次 PASS。该本地 MinGW 运行未开启 sanitizer，Linux sanitizer 结果以修复提交的 Actions 为准。
