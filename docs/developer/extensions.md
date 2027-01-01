# 玩法与平台扩展接口

[开发指南](README.md) · [会话 API](session.md) · [系统设计](../../DESIGN.md)

以下按调用方分组列出 `hrk` 命名空间下的接口。`= 0` 表示派生类必须实现，带函数体的方法提供默认行为。框架通过虚析构释放多态对象。接口声明摘自三个头文件，省略头部引用与命名空间。

## 1. 创建玩法模块

[game.h](../../src/interface/game/game.h) 的入口是 `IGameModule`。宿主先调用加载器取得只读谱面，再把谱面、PCM 和运行模式交给会话。会话构造时建立规则、计分和渲染实例，AutoPlay 加载时创建自动输入生成器。

```cpp
struct GameDescriptor {
  GameId id;
  uint32_t ruleVersion;
  uint32_t replayVersion = 1;
};
class IRuntimeChart {
public:
  virtual ~IRuntimeChart() = default;
  virtual uint64_t hash() const = 0;
  virtual size_t size() const = 0;
  virtual TimeNs endTime() const = 0;
};
class IChartLoader {
public:
  virtual ~IChartLoader() = default;
  virtual std::shared_ptr<const IRuntimeChart>
  load(const std::string &text) = 0;
};
class IGameModule {
public:
  virtual ~IGameModule() = default;
  virtual GameDescriptor descriptor() const = 0;
  virtual std::unique_ptr<IChartLoader> createChartLoader() = 0;
  virtual std::unique_ptr<IGameRules> createRules() = 0;
  virtual std::unique_ptr<IGameInput> createInput() = 0;
  virtual std::unique_ptr<IGameRenderer> createRenderer() = 0;
  virtual std::unique_ptr<IScoreSystem> createScoreSystem() = 0;
};
```

- `descriptor()` 标识玩法、规则与 Replay 格式。模块名到实现的映射在[组合层](../../src/app/composition.cpp)。直接构造 GameplaySession 可以绕开内置名称选择。要让现有应用能选择新模块，还需接入组合层、构建目标和宿主入口。
- 工厂通过 `unique_ptr` 交出所有权。规则和计分器的可变状态应随会话隔离。不要依赖每次 load 都会重建这些对象。
- `hash()` 用于录制兼容性校验，`size()` 用于预留判定与中断容量，`endTime()` 用于检查音频覆盖范围。编译时完成格式检查、排序和稳定 ID 分配。可对照 [Reference 加载器](../../src/games/reference/reference.cpp)。

## 2. 驱动规则与计分

```cpp
class IJudgmentSink {
public:
  virtual ~IJudgmentSink() = default;
  virtual void emit(const JudgmentResult &) = 0;
};
class IGameRules {
public:
  virtual IGameFeedback *feedback() { return nullptr; }
  virtual void discardContinuous(const IRuntimeChart &chart) { reset(chart); }
  virtual ~IGameRules() = default;
  virtual void reset(const IRuntimeChart &) = 0;
  virtual void advance(TimeNs, IJudgmentSink &) = 0;
  virtual void input(const InputEvent &, IJudgmentSink &) = 0;
  virtual bool hasContinuousState() const { return false; }
  virtual void interrupt(TimeNs, IJudgmentSink &) {}
  virtual bool complete() const = 0;
};
class IGameInput {
public:
  virtual ~IGameInput() = default;
  virtual std::vector<InputEvent> autoPlay(const IRuntimeChart &) = 0;
};
class IScoreSystem {
public:
  virtual ~IScoreSystem() = default;
  virtual void reset() = 0;
  virtual void add(const JudgmentResult &) = 0;
  virtual Score score() const = 0;
};
```

| 入口 | 调用约定 |
|---|---|
| `reset` | 加载及 seek 重建之前重置状态。重新绑定当前谱面，清除上一局进度 |
| `input` | 处理一个正式输入。一次 update 可能交付多个事件。Reference 在匹配前先推进到事件时间，避免漏掉更早的超时 |
| `advance` | 结算到给定歌曲时间。超时结果要能跨帧间隔重现，避免用当前绘制帧时间代替规则约定时间 |
| `IJudgmentSink::emit` | 规则发出一条判定，会话保存并调用计分器 add。直接再次调用 add 会重复计分 |
| `complete` | 查询规则是否完成。宿主仍应按会话状态推进至音频收尾 |
| `autoPlay` | 输出按歌曲时间排列的事件，保留同刻先后顺序。自动输入也会经过规则与计分器 |

**连续玩法。** 同步实现 `hasContinuousState`、`interrupt` 与 `discardContinuous`。前者标识仍在进行的持有或跟踪。Play 暂停及定位重建后，内核在已提交水位记录逻辑中断并调用 `interrupt`。停止和故障清理通过 `discardContinuous` 释放状态。回放读取中断时先 `advance` 至中断时刻，再 `interrupt`。可对照 [Mania](../../src/games/mania/mania.cpp) 和 [Arc](../../src/games/arc/arc.cpp)。

## 3. 绘制场景和反馈

```cpp
// Optional session-local view. No ownership transfer or extra clock reads.
class IGameFeedback {
public:
  virtual ~IGameFeedback() = default;
  virtual void draw(IRenderContext &, TimeNs song) const = 0;
  virtual void presented(TimeNs song) = 0;
  virtual void clearMarkers() = 0;
  virtual std::string page(size_t index, bool ended) const = 0;
};
class IGameRenderer {
public:
  virtual Error scene(const IRuntimeChart &c, TimeNs t, IRenderContext &out,
                      const IGameRules &) {
    render(c, t, out);
    return Error::Ok;
  }
  virtual ~IGameRenderer() = default;
  virtual void render(const IRuntimeChart &, TimeNs, IRenderContext &) = 0;
};
```

`scene` 默认委托 `render`。需要读取规则状态或报告失败的模块可重写 `scene`，仍要实现纯虚方法 `render`。规则可通过 `feedback()` 暴露借用视图。`draw` 使用歌曲时间，`presented` 用于确认提交，`clearMarkers` 清理提示。`page` 的 ended 表示正常结束，手动停止与故障不能据此显示正常结算。

[render.h](../../src/interface/render/render.h) 定义绘图命令，平台通过 [IRenderBackend](../../src/interface/platform/platform.h) 包围每帧。

```cpp
using TextureHandle = uint32_t;
struct Color {
  float r, g, b, a;
};
struct SpriteDrawCommand {
  Vec2 position;
  Vec2 size;
  Color color;
  TextureHandle texture = 0;
};
struct Vertex {
  float x, y, depth;
  Color color;
};
constexpr size_t vertexLimit = 1024;
struct Segment {
  EntityId id;
  TimeNs start, end;
};
inline bool validBatch(const Vertex *v, size_t n) {
  if (!v || !n || n > vertexLimit || n % 3)
    return false;
  auto unit = [] (float x) { return x >= 0 && x <= 1; };
  for (size_t i = 0; i < n; ++i) {
    const auto &p = v[i];
    auto c = p.color;
    if (!std::isfinite(p.x) || !std::isfinite(p.y) || !unit(p.depth) ||
        !unit(c.r) || !unit(c.g) || !unit(c.b) || !unit(c.a))
      return false;
  }
  return true;
}
class IRenderContext {
public:
  virtual bool supportsTriangles() const { return false; }
  virtual bool triangles(const Vertex *, size_t) { return false; }
  virtual void segments(const Segment *, size_t) {}
  virtual ~IRenderContext() = default;
  virtual void clear(Color color) = 0;
  virtual void sprite(const SpriteDrawCommand &command) = 0;
};
class IRenderBackend : public IRenderContext {
public:
  virtual bool begin() = 0;
  virtual void end() = 0;
};
```

调用次序为 `begin → scene → 可选反馈与触摸提示 → end`。begin 失败时立即返回，scene 失败仍调用 end。`FrameSubmission { bool success; TimeNs host; }` 可报告软件提交结果，不能据此推断屏幕实际发光时间。

基础上下文只需实现 clear 和 sprite。三角形支持由 `supportsTriangles()` 显式声明。`validBatch` 要求非空，顶点数为 3 的倍数且不超过 1024，x、y 有限，深度和 RGBA 均在 [0, 1]。`segments` 提供对象 ID 和时间段信息。实际批次记录见 [NullRenderBackend](../../src/platform/headless/headless.h)，设备提交见 [Harmony 实现](../../src/platform/harmony/backend.cpp)。

## 4. 实现音频与时钟

[platform.h](../../src/interface/platform/platform.h) 通过 `IAudioBackend` 将设备时间提供给内核。

```cpp
enum class AudioFailureStage { Other, Create, Restart, Start, Resume, Pause };
class IAudioBackend {
public:
  virtual ~IAudioBackend() = default;
  virtual Error load(const Pcm &pcm) = 0;
  virtual Error start() = 0;
  virtual Error pause() = 0;
  virtual Error resume() = 0;
  // Only true if the failed start/resume left the original resource idle and
  // reusable.
  virtual bool launchFailureRetrySafe() const { return false; }
  virtual AudioFailureStage failureStage() const {
    return AudioFailureStage::Other;
  }
  virtual Error seek(TimeNs time) = 0;
  virtual void stop() = 0;
  virtual TimeNs position() const = 0;
  virtual TimeNs duration() const = 0;
  // A matching device clock pair; false for manually driven backends.
  virtual bool clockSample(TimeNs &, TimeNs &) const { return false; }
  // Explicit opt-in: archived FIFO traces may also have a 40 ms grace.
  virtual bool reorderInputs() const { return false; }
  virtual TimeNs inputDeliveryGrace() const { return 0; }
};
```

- **资源与回调**。先 load 再 start。提前解码并准备 PCM，音频回调只复制样本、补零及更新位置，避免文件访问、内存分配和锁等待。stop 应能安全重复调用。
- **位置与采样**。`position()` 与 `duration()` 返回歌曲纳秒。`clockSample(host, song)` 成功时提供同一次设备查询的主机时间与音频时间，顺序不可颠倒。手动时钟可沿用 false。`SongClock` 在同一播放区间内单调推进。
- **进度监测**。提供 `MonotonicClock` 后，Playing 的 update 在音频尚未结束且 500 ms 无进展时报告 ClockStall。开始、恢复和播放中定位会重置基线。详见[时间实现](../../src/kernel/time/time.cpp)。
- **跨帧重排**。`reorderInputs()` 为 true 时 Play 要求 `inputDeliveryGrace() == 40 * ms`。只提供余量不会开启重排。到达音频末尾后继续静音供数，设备样本须覆盖[曲尾交付期](session.md#演奏计时与音画同步)，否则报告 EofTimeout。手动驱动的 FakeAudioBackend 默认两项都关闭。
- **启动失败**。仅当原资源仍闲置且可复用时，才让 `launchFailureRetrySafe()` 返回 true。通过 `failureStage()` 细分失败阶段，测试时覆盖启动、恢复、定位和收尾失败。

## 5. 宿主适配与观测

```cpp
class IInputBackend {
public:
  virtual ~IInputBackend() = default;
  virtual bool poll(RawInputEvent &) = 0;
  virtual void clear() = 0;
};
class IRenderSurface {
public:
  virtual ~IRenderSurface() = default;
  virtual uint32_t width() const = 0;
  virtual uint32_t height() const = 0;
};
class IFrameScheduler {
public:
  virtual ~IFrameScheduler() = default;
  virtual void setCallback(std::function<void(TimeNs)> callback) = 0;
  virtual void stop() = 0;
};
class IFileSystem {
public:
  virtual ~IFileSystem() = default;
  virtual std::vector<uint8_t> read(const std::string &path) = 0;
  virtual void write(const std::string &path,
                     const std::vector<uint8_t> &data) = 0;
};
class ILifecycleBackend {
public:
  virtual ~ILifecycleBackend() = default;
  virtual void setBackgroundCallback(std::function<void()> callback) = 0;
};
```

帧调度器和生命周期回调由宿主接线。普通输入后端用 poll 取出 RawInputEvent，再调用会话 push。采集原始调度时使用 [TracedPlatformQueue 与 InputTrace](../../src/kernel/diagnostics/input_trace.h) 保留来源和时序。

```cpp
// Composition
InputTrace& inputTrace();
CaptureError beginCapture(TraceHeader header);
CaptureError endCapture();
CaptureError exportCapture(const std::string& path) const;

// GameplaySession
void setTrace(InputTrace* trace);
InputTrace* trace() const;
Error pushTraced(const InputEnvelope& event);
void finishTrace(InputTrace::Scope&, Error result = Error::Ok) const;
```

组合层已将会话绑定到自身的 InputTrace。直接注入时由调用方管理其生命周期。在 Created 状态选好模块，填写运行标识、构建与设备信息、资源摘要及对应的 policyVersion，保留 moduleKey 为空供组合层绑定。开始采集后再 load。结束播放后依次 endCapture 和 exportCapture，逐次检查 `CaptureError`。实现示例见[输入采集测试](../../tests/input_trace_tests.cpp)与[校准测试](../../tests/calibration_tests.cpp)。

Replay 只保留正式输入与逻辑中断。调查队列溢出、拒绝原因、调度时序或时钟故障时，还需采集原始轨迹。`TraceIncomplete` 等错误说明证据存在缺口，不能仅凭重放得分一致判断所有触摸均被接收。

## 6. 接入自检

1. 用相同资源对比 Play 录制与 Replay，改变帧间隔，逐条核对判定。参考[回放矩阵](../../tests/replay_matrix.cpp)。
2. 覆盖同刻输入、暂停恢复、向前和向后 seek、连续状态中断及 EOF。参考[多轨集成](../../tests/mania_integration.cpp)、[手势测试](../../tests/gesture_tests.cpp)。
3. 运行 `node tools/check-architecture.mjs` 核对依赖边界。在已构建的主机目录执行 CTest。涉及真实触摸、音频和显示时另按[设备步骤](../../tests/DEVICE.md)验证。
