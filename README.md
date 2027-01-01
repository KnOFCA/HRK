# Harmony Rhythm Kernel（HRK）

本项目采用 [MIT + No Claude（MITNC-1.0）](LICENSE)，允许商业使用。第 2 条列明的排除方（包括 Anthropic）不获得许可，转授权和提供项目内容也须遵守该条限制。

当前为完整开发分支 `dev`。仅接入 C++ 内核请使用 `master`。发布时按[分支设计](specs/engineering/kernel-release/design.md)同步，避免将完整开发树合入发布分支。

C++17 音游内核原型：同一 ReferenceGame 通过接口组合 Headless 和 Harmony Backend。支持音频时钟、带时间戳的输入、BPM 时间轴、PERFECT/MISS、Play / Replay / AutoPlay 和跨帧率确定性重放。

## 当前进度

2027-01-01 已签收[演奏计时与音画同步内核](docs/acceptance/timing-sync.md)。[宿主接入示例](docs/developer/session.md#演奏计时与音画同步)涵盖可选呈现预测、校准、诊断和曲尾等待。PFH 实机验收另行安排。

[四个参考模块](specs/product/README.md)包括 ReferenceGame、Mania、Arc 和 Gesture。v0.2.0 是最近通过产品验收的版本。v0.3.0 已完成 S5 阶段签收，真人手势辨识未通过。v0.1.4fix 的反馈可读性另行复测。

[版本与证据](VALIDATION.md) · [复测与后续路线](docs/ROADMAP.md) · [变更记录](docs/changes/CHANGELOG.md) · [历史档案](docs/archive/README.md)

## 四轨示例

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

| 内容 | 文档 |
|---|---|
| C++ 内核开发 | [接入示例](docs/developer/README.md)、[会话与类型](docs/developer/session.md)、[扩展接口](docs/developer/extensions.md) |
| 开发协议 | [AGENTS](AGENTS.md)、[agent](agent.md)、[贡献指南](CONTRIBUTING.md) |
| 系统规格与架构 | [SPEC](SPEC.md)、[DESIGN](DESIGN.md) |
| 任务与验证 | [TASKS](TASKS.md)、[TEST_PLAN](TEST_PLAN.md)、[VALIDATION](VALIDATION.md) |
| v0.1.0 契约 | [功能规格](specs/product/rhythm-kernel/spec.md)、[原始 TC](specs/product/rhythm-kernel/acceptance.md) |
| 工具链与设备验证 | [TOOLCHAIN](docs/TOOLCHAIN.md)、[设备步骤](tests/DEVICE.md) |
| 规格导航 | [组织规则](specs/README.md)、[各版本五件套](specs/product/README.md) |

治理检查：Git Bash 执行 `bash tools/sdd/check.sh`。产品测试结果不由治理检查替代。
