# Harmony Rhythm Kernel（HRK）

C++17 音游内核原型：同一 ReferenceGame 通过接口组合 Headless 和 Harmony Backend。支持音频时钟、带时间戳的输入、BPM 时间轴、PERFECT/MISS、Play / Replay / AutoPlay 和跨帧率确定性重放。

v0.1.0 已完成实现与本轮验收（Accepted，未对外发布）：主机 92 项自动化测试通过，125 个原验收用例中 124 PASS、1 个条件性 120 Hz 用例记为 UNSUPPORTED_DEVICE。已完成 DevEco 模拟器验收及最终安装包的非人工真机补测，真机 60 秒基线最低 55 FPS；证据及限制见 [验证记录](VALIDATION.md)。

[v0.1.2 运行时可靠性与异常恢复](specs/product/runtime-reliability/spec.md)。已完成 TASK-001～008，主机与真机验收通过，已[签收归档](specs/product/runtime-reliability/validation.md)，未对外发布。覆盖主机故障注入、定位失败恢复、时钟健康监测、命令清理、生命周期错误传递和故障轨迹重放。见[任务计划](specs/product/runtime-reliability/tasks.md)与[后续路线](docs/ROADMAP.md)。

[v0.1.3 时钟精度、校准与低延迟反馈](specs/product/timing-calibration/spec.md)已通过 [S4 主机与真机验证](specs/product/timing-calibration/validation.md)，已签收归档，未发布。

[v0.1.4 Mania 多轨参考规则与长按](specs/product/mania-reference/spec.md)已通过主机和真机验证，S5 已签收归档，未发布。见[签收记录](specs/product/mania-reference/validation.md)、[任务计划](specs/product/mania-reference/tasks.md)和[路线图](docs/ROADMAP.md)。

[v0.1.4fix Mania 真人可玩性与判定反馈](specs/product/mania-feedback/spec.md)已完成[两局全 MISS 调查](specs/product/mania-feedback/investigation.md)和真人对照。S5 已带阻塞项签收，反馈可读性仍待复测，整体验收 BLOCKED。

[v0.2.0 连续触摸、Arc 轨迹判定与 3D 玩法场景](specs/product/arc-reference/spec.md)已通过 S4 主机与真机验收。停止当前局后可按 Reference → Mania → Arc 切换。[S5 已签收归档](specs/product/arc-reference/validation.md)，未发布。见[任务计划](specs/product/arc-reference/tasks.md)和[路线图](docs/ROADMAP.md)。

当前迭代 [v0.3.0 Slide、Flick、Trace 与多指换手](specs/product/gesture-reference/spec.md)已增加第四个手势参考模块。已完成 [S5 阶段签收](docs/acceptance/v0.3.0.md)。AC-006 真人辨识仍阻塞产品验收，未发布。见[任务计划](specs/product/gesture-reference/tasks.md)。

在仓库根目录运行四轨示例（Windows Release 构建）

```powershell
$audio = 'src/app/harmony/entry/src/main/resources/rawfile/mania_clicks.wav'
build/host/Release/hrk_headless.exe --auto mania tests/data/charts/mania_mixed.json $audio
# 使用从设备导出的 Mania 录制文件
build/host/Release/hrk_headless.exe --replay mania tests/data/charts/mania_mixed.json $audio session.replay
```

Harmony 默认加载 ReferenceGame。点「停止」再点「切换至 Mania」进入四轨示例。见[设备操作步骤](tests/DEVICE.md)。

## 构建与测试

```powershell
cmake -S . -B build/host -G "Visual Studio 17 2022" -A x64
cmake --build build/host --config Debug
ctest --test-dir build/host -C Debug --output-on-failure
build/host/Debug/hrk_headless.exe tests/data/charts/simple_sequence.json tests/data/audio/short_test.wav tests/data/replay/mixed.replay
```

Linux 可用 `cmake -S . -B build/host -G Ninja`，随后 build / ctest；CI 额外启用 AddressSanitizer / UBSan。

```powershell
python tools/prepare-harmony.py
python tools/harmony/harmony_build.py --project src/app/harmony --deveco "<DevEco Studio 安装目录>" --no-repair-links
```

在 DevEco 打开 `src/app/harmony`，为应用配置开发签名后安装。设备相关签名仅保存在被忽略的本地 build-profile.json5；可共享配置在 build-profile.template.json5。不要提交证书、私钥或口令。

应用操作：选择 Play / Replay / AutoPlay 加载资源，点击“开始”。Replay 默认加载固定 mixed 夹具；保存过本次输入后则回放内存中的记录。“保存 Replay”同时保存 session.replay 和 session-result.json 到应用 filesDir，供 Headless 对比。

## 阅读入口

[v0.1.1 输入可靠性](specs/product/input-reliability/spec.md) 已于 2026-12-27 签收。TASK-001～008 全部完成，AC-001～006 均通过。详见[签收记录](specs/product/input-reliability/validation.md)和[证据总清单](evidence/PROD-INPUT-RELIABILITY/2026-12-27-task008/manifest.json)。

| 内容 | 文档 |
|---|---|
| 开发协议 | [AGENTS](AGENTS.md)、[agent](agent.md)、[贡献指南](CONTRIBUTING.md) |
| 系统规格与架构 | [SPEC](SPEC.md)、[DESIGN](DESIGN.md) |
| 任务与验证 | [TASKS](TASKS.md)、[TEST_PLAN](TEST_PLAN.md)、[VALIDATION](VALIDATION.md) |
| v0.1.0 契约 | [功能规格](specs/product/rhythm-kernel/spec.md)、[原始 TC](specs/product/rhythm-kernel/acceptance.md) |
| 工具链与设备验证 | [TOOLCHAIN](docs/TOOLCHAIN.md)、[设备步骤](tests/DEVICE.md) |
| 历史基线 | [迁移记录](docs/migration/SDD_ARCHITECTURE_MIGRATION.md) |

治理检查：Git Bash 执行 `bash tools/sdd/check.sh`。产品测试结果不由治理检查替代。

本轮已按用户授权正式签收（保留已知问题）；Git 版本与后续优先整改见 [签收记录](docs/acceptance/v0.1.0.md)。
