# 演奏计时与音画同步 · 主机验证

2026-12-31，Windows x64，Visual Studio 2022、MSVC 19.44、CMake 3.27.3、Node 24.18。dev 基线 ccdfae0，未提交工作树。执行范围为主机合成数据。版本与本地产物哈希见[清单](../../../evidence/PROD-TIMING-SYNC/2026-12-31-host/manifest.json)。

## 复现与回归

在仓库根目录运行。将 Debug 换成 Release 可复测另一配置。单独定位一组时在 hrk_timing_sync.exe 后加 AC03 等编号。

```powershell
git diff 4341776 HEAD -- src/kernel src/interface
cmake -S . -B build/sync -G "Visual Studio 17 2022" -A x64
cmake --build build/sync --config Debug -j 8
build/sync/Debug/hrk_timing_sync.exe
ctest --test-dir build/sync -C Debug -j 5 --output-on-failure
& 'C:\Program Files\Git\bin\bash.exe' tools/sdd/check.sh
```

| 阶段 | 初测 | 复测 |
|---|---|---|
| 基线 | 两处源码目录无差异，原 Debug CTest 16/16 PASS。仅加入 AC01–05 时 01、02、04 PASS | 新旧测试合跑 Debug、Release 各 17/17 PASS |
| 曲尾 | AC03 在 30040 ms 提前结束，AC05 在 290 ms 前退出 Playing，均 FAIL | 改用单调时钟后两个断言均 PASS。首次全量 15/17，旧 ReplayFull 故障夹具仍依赖第八次调用，注入时钟后相关两入口通过 |
| 采样、呈现、统计、校准 | 先写断言时新头文件尚不存在，编译 C1083，未计为行为复现。AC14 增补乱序回调后计数错误 FAIL | 拒绝乱序样本后聚焦 AC01–18 全部 PASS |
| 兼容与确定性 | 新增正偏移曲尾中间帧后 16/17，校验器报 Missing or extra backend call | 显式区分归档与 elapsed 策略后通过。另用 hrk_runtime_trace 产出的 Replay.jsonl 以 --eof-policy elapsed 最小化事件 1 并重放，均退出 0 |
| 静态与治理 | SDD 初测缺工作流术语。系统 Clang 16 与自动选中的 VS18 STL 不匹配 | 补齐工作流后 SDD PASS。VS2022 Clang 19.1.5 配 14.44.35207 头文件，-std=c++17 -Wall -Wextra -Wpedantic -Werror -Isrc -fsyntax-only 检查 timing_sync.cpp、session.cpp、轨迹 main.cpp 及文档 Display 示例 PASS |

## 分项记录

[断言输入与门槛](spec.md) · [测试入口](test-plan.md)。以下每组均在 Debug 与 Release 执行。

| 组 | 结果 | 观测 |
|---|---|---|
| AC01 | PASS | 旧绘制时间、逐音结果及回放一致，旧调用方和轨迹另由 CTest 覆盖 |
| AC02 | PASS | 同刻顺序 2、1，录制均为 500 ms，回放判定一致 |
| AC03 | PASS | 30188 ms 收到事件，30190 ms 结束，仅录制一次 29999 ms |
| AC04 | PASS | 0 与 −150 均在 30040 ms 收尾，越界未录制 |
| AC05 | PASS | 60/120/144 Hz 均等待至 290 ms，289 ms 恢复可正常完成 |
| AC06 | PASS | 映射 490、518，区间前拒绝。乱序不能污染输入或证明 EOF |
| AC07 | PASS | 暂停恢复、旧区间拒绝、后跳与停止通过 |
| AC08 | PASS | 100 ms 可用，101 ms 过期，恢复可用，ClockStall 仍生效 |
| AC09 | PASS | 120 Hz 共 601 个查询点严格递增且误差不超过 1 ms |
| AC10 | PASS | 四种同步间隔下，80/160 ms 两点残差和重复查询通过 |
| AC11 | PASS | ±60 ms 均重锚，负跳保持下限后追上 |
| AC12 | PASS | 546/530 ms，三种回退原因分开，反馈仍为 500 ms |
| AC13 | PASS | 首尾夹取、暂停与重复绘制均未提交输入或成绩 |
| AC14 | PASS | P95/P99/最大间隔 95/99/100 ms，300 个间隔覆盖 44 项，分配计数未增 |
| AC15 | PASS | +20、−20.5、正负边界、越限、样本不足和非法配置通过 |
| AC16 | PASS | MAD 30 接受、31 拒绝，预览、重复与漏拍通过 |
| AC17 | PASS | 四档刷新率 × 两种绘制方式 × 三档偏移，四音含漏击，暂停恢复，Play/Replay 和 AutoPlay 各自对照。Reference 无连击字段，按逐音等级推导 1、2、0、1 |
| AC18 | PASS | FIFO、LegacyTrace、恢复与提交失败通过，失败未推进反馈和显示下限 |

## 2027-01-01 独立复核

最终主机结果 **PASS**。Debug 与 Release 均单独执行 AC01–AC18 全部通过，独立测试 16/16，通过 CTest 18/18（含上述两个测试入口）。Clang 19.1.5 对两个计时测试、time.cpp、session.cpp 及轨迹 main.cpp 的 C++17 严格语法检查通过，SDD 检查与 git diff --check 通过。未发现剩余 P0，内核复核条件满足。产品验收另记。[本轮清单](../../../evidence/PROD-TIMING-SYNC/2027-01-01-review/manifest.json) 以未提交工作树的内容哈希区分上轮结果。

用户明确委派只读子代理。首轮按规格逐项对照实现和原测试，第二轮复核修复及新增断言，并对 FIFO 修复回查。代理只做源码复核，主执行者另建 [独立测试](../../../tests/timing_review.cpp)，用可分别控制位置、采样、主机时刻的后端和直接记录规则输入的探针执行测试。原用例见 [timing_sync.cpp](../../../tests/timing_sync.cpp)。

### 发现及修复

| 首次失败 | 定位和处理 |
|---|---|
| AC03 已达截止的时间对先于 position 到达曲长。第二次读到相同值时仍处于 Playing | SampleHistory 区分原样重复和冲突值。原样重复可用于截止检查，不重设输入映射 |
| AC06 极大未来时间戳导致提前正常 EOF，AC18 AutoPlay 非法样本抛出 InvalidArgument | advance 在读取进度时钟后校验时间对，拒绝未来、旧区间和无效值 |
| AC06 越界样本导致新轨迹重放报 Missing or extra backend call | elapsed 校验和内核共用采样检查。runner 允许重现原始异常查询，继续严格校验位置和锚点。tests/calibration_tests.cpp 录制并重放该情形 |
| AC12 前瞻合法但映射越界时画面退回起点 | renderTimed 改用回调时刻重估，只计一次降级 |
| AC13、17 仅绘制读到的 150 ms 瞬时位置污染 120 ms 更新的水位 | Runtime 绘制改用 SongClock::observe，零次、一次、八次绘制均得到 80 ms 水位，90 ms 事件均能交付 |
| AC06、18 第二轮复核发现 FIFO 接受倒序锚点，原先 520 ms 输入被错误拒绝 | 复用当前映射时间对校验。倒序和同刻冲突均不覆盖可信值。修复后由只读代理回查代码 |

首轮全量测试中，输入轨迹夹具使用 10 s 主机时间配 20 s 设备时间，导致 TRACE-STALE-AND-MAPPED-RANGE 和依赖它的 CLI 测试失败。修正虚拟时间，使样本已发生且播放有进展，保留区间前、映射越界两项断言。未改变旧轨迹解释。

### 逐项复核证据

| AC | 补充对照或原始断言 | 复核结果 |
|---|---|---|
| AC01 | 固定 mixed.replay 与独立四音预期、300 分、原字节往返，旧 render 时间仍按歌曲位置 | PASS |
| AC02 | 规则直接收到两个 500 ms，录制指针顺序 2、1，回放不重复扣偏移 | PASS |
| AC03 | 原 30188 ms 交付案例及规则探针，曲尾按事件交付、暂停仅一次，重复设备块能结束 | PASS |
| AC04 | 三档偏移均包含曲长端点，越过 1 ns 不进入规则，原用例另测越过 1 ms | PASS |
| AC05 | 同刻更新 100 次不超时，边界前 1 ns 等待，跨过边界报错且反馈无正常成绩，三档频率与恢复通过 | PASS |
| AC06 | 映射、乱序、极值、恢复可信采样及异常录制回放通过 | PASS |
| AC07 | 会话恢复拒绝旧锚点，跳转前 1 ns 输入被拒，视觉恢复首样本为 502 ms | PASS |
| AC08 | 同一会话 100、101、1000 ms 均显示 100 ms，降级两次，随后 ClockStall | PASS |
| AC09 | 120 Hz 五秒 601 个点，逐点推进、误差合规 | PASS |
| AC10 | 四种均匀步长及不等步长、正负两种误差，重复查询与解析解相符 | PASS |
| AC11 | 双向重锚，落后时逐毫秒检查 100 至 150 ms 保持，再恢复 | PASS |
| AC12 | 546/530 ms 对照及反馈隔离，额外覆盖映射上界 | PASS |
| AC13 | 首尾、暂停及绘制次数对照，跳绘和重复绘制保持正式记录 | PASS |
| AC14 | 256 项满窗淘汰首个长间隔，独立提交流与呈现流、分位数、重置和分配检查 | PASS |
| AC15 | 正负半毫秒舍入、超限半纳秒、热身、样本不足和参数错误 | PASS |
| AC16 | MAD 超限半纳秒、整数边界、等距选拍、预览、漏拍与重复点击 | PASS |
| AC17 | 四档频率与预测开关另测 Mania 持有中断。1240 ms 中断位于第一个输入后，跳绘、重绘和回放的判定与录制字节一致 | PASS |
| AC18 | 失败提交后连续两次成功只产生一个 20 ms 提交间隔，真实呈现仍不可用。FIFO、LegacyTrace、恢复失败及 AutoPlay 异常采样通过 | PASS |

### 重跑命令

在仓库根目录使用前述 CMake 配置。每个构建均单独执行各 AC，随后全量回归。

```powershell
foreach ($cfg in 'Debug','Release') {
  cmake --build build/sync --config $cfg -j 8
  foreach ($n in 1..18) { & "build/sync/$cfg/hrk_timing_sync.exe" ('AC{0:D2}' -f $n) }
  & "build/sync/$cfg/hrk_timing_review.exe"
  ctest --test-dir build/sync -C $cfg -j 5 --output-on-failure
}
& 'C:\Program Files\Git\bin\bash.exe' tools/sdd/check.sh
```

## 2027-01-01 归档

复核工作树已保存为 `03ea3f0`，稳定引用为 `refs/tags/validation/PROD-TIMING-SYNC/2027-01-01`。提交前校验源码、测试、工具、规格和设计修订号，逐一核对复核清单中的 16 项 SHA-256。主分支验证见[发布树记录](../../engineering/kernel-release/validation.md)。[签收清单](../../../evidence/PROD-TIMING-SYNC/2027-01-01-archive/manifest.json)关联开发与主分支提交。

## 未验证

没有接入 PFH、编译平台 SDK 或测量 DAL-W20 的真实出声与亮屏。未评审生产平滑参数，未做跨版本二进制 ABI 互换测试。内核签收见[归档记录](../../../docs/acceptance/timing-sync.md)。
