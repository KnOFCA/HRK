# 会话 API 与数据定义

[开发指南](README.md) · [扩展接口](extensions.md) · [会话实现](../../src/kernel/gameplay/session.cpp)

以下原型取自 C++17 头文件，省略命名空间、私有成员和部分函数体。类型位于 `hrk`。协议和验收条件以[功能规格](../../specs/product/README.md)为准。

## 1. 装配与生命周期

[app/composition.h](../../src/app/composition.h) 接收文件内容。`chart` 是原始文本，`audio` 是 WAV 字节，`replay` 仅在 Replay 模式读取，其他模式传 `{}`。

```cpp
class Composition {
public:
  explicit Composition(IAudioBackend&, const MonotonicClock* progressClock = nullptr);
  Error selectGame(const std::string& name, bool trial = false);
  GameDescriptor descriptor() const;
  bool idle() const;
  TimingSettings settings() const;
  Error setTiming(double input, double visual, bool preview, bool trial = false);
  Error load(const std::string& chart, const std::vector<uint8_t>& audio,
             RuntimeMode mode, const std::vector<uint8_t>& replay);
  GameplaySession& session();
};
```

| 模块名 | gameId | ruleVersion | replayVersion | 实现 |
|---|---:|---:|---:|---|
| `reference`（默认） | 1 | 1 | 1 | [ReferenceGame](../../src/games/reference/reference.h) |
| `mania` | 2 | 1 | 2 | [ManiaGame](../../src/games/mania/mania.h) |
| `arc` | 3 | 1 | 2 | [ArcGame](../../src/games/arc/arc.h) |
| `gesture` | 4 | 1 | 2 | [GestureGame](../../src/games/gesture/gesture.h) |

`idle()` 在 Created 或无故障的 Finished 为真。切换要求空闲、未试校且无活动采集。**每次成功切换都会替换会话**，即使名称相同，也要重新取得 `session()` 和所有派生引用。失败时检查返回值，不能假设新模块已生效。

[GameplaySession](../../src/kernel/gameplay/session.h) 接收已编译的只读谱面、解码后的 PCM 和可选回放对象。直接装配时让玩法、音频后端和可选时钟比会话活得更久。析构会停止音频，避免多个活动会话共用同一后端。会话共享谱面所有权，复制传入的 Replay。后端若异步使用 PCM，需在 `load` 内保存样本，组合层的局部 PCM 会随调用结束而销毁。

```cpp
enum class ControlPolicy { Runtime, LegacyTrace };
enum class RuntimeMode : uint8_t { Play, Replay, AutoPlay };
enum class SessionState : uint8_t { Created, Loading, Ready, Playing, Paused, Finished };

class GameplaySession : public IJudgmentSink {
public:
  GameplaySession(IGameModule& game, IAudioBackend& audio,
                  ControlPolicy policy = ControlPolicy::Runtime,
                  const MonotonicClock* progressClock = nullptr);
  ~GameplaySession() override;
  Error load(std::shared_ptr<const IRuntimeChart> chart, const Pcm& pcm,
             RuntimeMode mode, const Replay* replay = nullptr, TimingSettings settings = {});
  Error start(TimeNs host);
  Error pause();
  Error resume(TimeNs host);
  Error seek(TimeNs time, TimeNs host);
  void stop();
  Error push(const RawInputEvent& event);
  Error update(TracedPlatformQueue* platform = nullptr);
  Error render(IRenderBackend& output, TimeNs host,
               const FrameSubmission* submission = nullptr);
  SessionState state() const;
  TimeNs time() const;
  TimeNs committedTime() const;
  size_t committedRecords() const;
};
```

以下按默认 `Runtime` 策略说明。`LegacyTrace` 用于旧调度轨迹重现。枚举见 [runtime.h](../../src/kernel/base/runtime.h)。

| 调用 | 前置状态 | 成功后及副作用 |
|---|---|---|
| `load` | Created、Ready、Finished | 经 Loading 到 Ready。音频须覆盖谱面结束时间。Play 新建录制，Replay 校验并复制，AutoPlay 请求模块生成输入 |
| `start(host)` | Ready | 进入 Playing，建立主机与歌曲时间锚点 |
| `push(event)` | Playing 且 Play | 仅入队。最终是否接受由后续更新决定 |
| `update()` | Playing | 处理到期输入、推进规则和超时，结束时进入 Finished |
| `pause()` | Playing | 到 Paused，冻结时间、清除待处理输入与触点。Play 存在连续状态时记录中断 |
| `resume(host)` | Paused | 回到 Playing，重新锚定时间 |
| `seek(time, host)` | Ready、Playing、Paused | 保持状态，清队列和触点，重建至目标时刻，包含同刻输入。目标须位于音频范围内 |
| `stop()` | 任意 | 幂等，进入 Finished。再次播放先 load |

**定位会改变 Play 的录制分支。** 目标之后的输入和中断会被截断，重建后仍有连续状态时记录中断。Replay 与 AutoPlay 只移动读取进度。定位可能从起点重新计算，放在控制路径执行。

`time()` 读取歌曲时钟，`committedTime()` 给出规则已推进的时间水位。Play 的 `committedRecords()` 为录制条数，另外两种模式返回已消费的输入与中断总数。绘制使用独立的 `render` 调用，不能靠绘制推进判定。

## 2. 时间、坐标和输入

[base.h](../../src/kernel/base/base.h) 定义单位与公共结构。[time.h](../../src/kernel/time/time.h) 处理时钟映射，[input.h](../../src/kernel/input/input.h) 提供输入队列和触点状态。

```cpp
using TimeNs = int64_t;
using DurationNs = int64_t;
using Beat = double;
using EntityId = uint64_t;
using ResourceId = uint32_t;
using GameId = uint32_t;
using JudgmentId = uint32_t;
constexpr TimeNs ms = 1000000;
constexpr TimeNs second = 1000000000;
constexpr TimeNs maxTime = 86400 * second;
TimeNs monotonicNow();
double seconds(TimeNs value);
double milliseconds(TimeNs value);

struct Vec2 { float x = 0; float y = 0; };
enum class InputPhase : uint32_t { Down, Move, Up, Cancel };
struct RawInputEvent {
  uint32_t pointerId = 0;
  InputPhase phase = InputPhase::Down;
  Vec2 position;
  TimeNs hostTime = 0;
};
struct InputEvent {
  uint32_t pointerId = 0;
  InputPhase phase = InputPhase::Down;
  Vec2 position;
  TimeNs songTime = 0;
};
struct TimingSettings {
  int inputMs = 0, visualMs = 0;
  bool preview = false;
  bool valid() const;
  bool operator==(const TimingSettings& other) const;
};
```

- `hostTime` 是触摸发生时的原始单调纳秒时间，与 start、resume、seek 的 host 同域。传入处理函数执行时间会把分发延迟计入判定。`songTime` 是映射后的歌曲纳秒，范围 0 到 24 小时。
- `position` 的两个分量都必须有限且位于 [0, 1]。平台负责从视口坐标转换。保留原始 pointerId，同一触点从 Down 到 Up 或 Cancel 使用同一 ID。内核跟踪最多 32 个活动触点。
- 会话输入队列容量 2048，单生产者、单消费者。满时拒绝新事件。建议由平台队列承接异步事件，在会话线程依次交付、更新和绘制。清队列前协调生产者。`update(platform)` 的参数用于特定状态转换后的清理，不会自动轮询或转发平台输入。
- `ClockMapper::anchor` 开启新时间区间，`synchronize` 只更新对照点。映射值为锚点歌曲时间加事件与锚点的主机时间差。早于区间起点的事件会被拒绝。

### 校准示例

`setTiming` 要求传入进度时钟、空闲且未处于试校，两个偏移均为 −150 至 +150 的整数毫秒，在下一次 load 生效。Play 开启重排时，输入时间为映射值减 `inputMs * ms`。例如 520 ms 的输入在 +20 ms 下按 500 ms 判定。相同校正时间保持入队顺序。早于已提交水位的事件无法回滚。默认 FakeAudioBackend 走 FIFO 路径，不应用这项输入校正。

场景绘制时间为歌曲时间加 `visualMs * ms`，限制在音频范围内。反馈视图仍使用歌曲时间。`preview` 为重排路径的 Down 提供临时提示。Replay 已保存正式输入时间，回放不重复扣偏移。详见[校准规格](../../specs/product/timing-calibration/spec.md)和[重排策略](../../specs/product/input-reliability/spec.md)。

## 3. 资源和节拍

```cpp
struct Pcm {
  uint32_t sampleRate = 48000, channels = 2;
  std::vector<int16_t> samples;
  uint64_t frames() const;
  TimeNs duration() const;
};
Pcm decodeWav(const std::vector<uint8_t>& bytes);
struct TempoPoint { Beat beat; double bpm; };
class TimingMap {
public:
  explicit TimingMap(std::vector<TempoPoint> tempos);
  TimeNs beatToTime(Beat beat) const;
  Beat timeToBeat(TimeNs time) const;
};
```

[NativeFileSystem](../../src/kernel/resource/resource.h) 按二进制读写，读取上限 128 MiB。[decodeWav](../../src/kernel/audio/audio.cpp) 接受 48 kHz、单或双声道、小端 PCM16 WAV。`frames()` 为样本数除以声道数，`duration()` 返回整数纳秒。自行构造 PCM 时确保采样率和声道数有效、样本构成完整帧。

[TimingMap](../../src/kernel/timeline/timeline.h) 接收 1 至 4096 个变速点，首拍为 0，拍号严格递增且在 [0, 1000000]，BPM 有限且在 (0, 1000]。例如 `TimingMap map({{0, 120}, {4, 60}});` 中第 4 拍是 2 秒，第 5 拍是 3 秒。转换到纳秒时四舍五入。非法参数可抛出 `Failure`。

## 4. 判定、录制和重放

```cpp
struct JudgmentResult {
  EntityId entity;
  JudgmentId type;
  TimeNs targetTime, inputTime, error;
};
struct Score { uint64_t value = 0; uint32_t perfect = 0, miss = 0; };

// GameplaySession 公共成员
Score score() const;
const std::vector<JudgmentResult>& judgments() const;
const Replay& replay() const;
void showFeedback(bool enabled);
IGameFeedback* feedback() const;
std::string feedbackPage(size_t index) const;
```

`entity` 指向谱面对象，`type` 由玩法解释。核对判定时同时比较目标时间、输入时间和误差。超时 MISS 的输入时间可能是规则生成的时间，不能据此推断玩家确实触摸过屏幕。`showFeedback` 只在 Ready 生效，无反馈实现时 `feedback()` 返回空指针，页面为空字符串。跨 load、seek 或切换模块保存结果时先复制数据。

[replay.h](../../src/kernel/replay/replay.h) 定义内存对象，[replay.cpp](../../src/kernel/replay/replay.cpp) 负责小端读写。不要直接写出 C++ 对象内存。

```cpp
struct ReplayHeader {
  uint32_t formatVersion = 1, kernelVersion = 1;
  GameId gameId = 1;
  uint64_t chartHash = 0;
  uint32_t ruleVersion = 1;
};
struct Interruption { TimeNs time; size_t inputsBefore; };
struct Replay {
  ReplayHeader header;
  std::vector<InputEvent> events;
  std::vector<Interruption> interruptions;
  size_t size() const;
};
void validateReplay(const Replay& replay, uint64_t chartHash, GameId gameId,
                    uint32_t ruleVersion, uint32_t formatVersion = 1);
std::vector<uint8_t> serializeReplay(const Replay& replay);
Replay deserializeReplay(const std::vector<uint8_t>& bytes);
```

1. 保留谱面原始字节，包括换行。解析 Replay 后，向 `validateReplay` 传入当前谱面 `hash()` 和模块描述符的 id、ruleVersion、replayVersion。末参数默认 1，v2 模块要显式传入 2。会话加载还会检查音频长度和中断语义。
2. `events` 按 songTime 非递减，最多 100 万条。v2 另允许最多 10 万条中断。`inputsBefore` 表示中断前已消费的输入数，负责区分同一时刻先输入还是先中断。不要将两组数据仅按时间重新排序。
3. 文件头为 32 字节，含 `HRKR`、版本、模块、谱面哈希、规则和记录总数。v1 每条输入 24 字节，v2 每条记录 28 字节，前 4 字节区分输入 0 与中断 1。详见[原型契约](../../specs/product/rhythm-kernel/spec.md)和[连续状态与 v2 契约](../../specs/product/mania-reference/spec.md)。

## 5. 错误和诊断

```cpp
const char* errorName(Error error);
void require(bool condition, Error error);

// GameplaySession 公共成员
FaultCause faultCause() const;
bool pauseFailed() const;
const Diagnostics& diagnostics() const;
uint64_t overflowCount() const;
```

控制与更新调用返回 `Error`。`require(false, e)` 抛出派生自 `std::runtime_error` 的 `Failure`，其 `error` 字段保存错误码。文件、解码、谱面和回放工具可能抛出该异常。`Composition::load` 会将捕获的 `Failure` 转换为返回值。加载失败后先检查状态，再重新加载有效资源。

| Error | 排查与处理 |
|---|---|
| Ok | 该调用成功。入队成功仍需检查更新结果 |
| InvalidArgument、InvalidState | 检查时间、坐标、参数范围、当前状态和运行模式 |
| ResourceNotFound、AudioInvalid、ChartParseError | 检查读写路径、WAV 头、所选玩法与谱面格式 |
| UnsupportedVersion、ReplayInvalid | 检查版本、长度、记录类型、时序和中断有效性 |
| ReplayChartMismatch、ReplayIncompatible | 前者核对谱面原始字节，后者核对模块、规则和回放格式 |
| StaleInput、LateInput | 分别检查时间区间起点与判定水位。记录拒绝原因，避免重新打时间戳补交 |
| QueueFull、ReplayFull | 前者检查队列或重排缓冲。后者检查暂停结果并保存已有录制 |
| BackendFailure | 连同 state、faultCause、pauseFailed 排查音频、绘制、采集或分配失败 |

`Finished` 也可能来自手动停止或故障。记录调用返回值及 [FaultCause](../../src/kernel/base/runtime.h) 的 None、Seek、ClockStall、EofTimeout、EofPause、Pause、Start、Resume、Recording。启动或恢复失败只在后端声明可安全重试时保留原状态。故障终止后重新 load，单独 stop 不清除故障。详见[运行时故障测试](../../tests/runtime_faults.cpp)。

`Diagnostics` 记录 frames、inputs、judgments、rejectedInputs、reorderDropped、previewDropped、pendingPeak、fps 和 maxInputDelay。`fps` 来自相邻绘制主机时间差，`overflowCount()` 单独统计会话队列溢出。注意 seek 会重建输入和判定计数。区间性能统计见 [FrameCapture](../../src/kernel/diagnostics/frames.h)。
