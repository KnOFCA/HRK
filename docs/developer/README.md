# HRK 内核开发指南

HRK 将歌曲时钟、输入排序、会话控制和录制交给 C++17 内核。玩法模块决定如何读谱、判定、计分和绘制。宿主提供音频、触摸和帧调度。以下以仓库中 v0.3.0 S5 时的实现为准，命名空间为 `hrk`。

| 目标 | 从这里开始 |
|---|---|
| 在主机上运行一局并验证回放 | 本页示例、[命令行实现](../../src/app/headless.cpp) |
| 控制播放、接入实时输入、导出 Replay、排查错误 | [会话 API 与数据定义](session.md) |
| 新增玩法、实现音频或渲染后端 | [扩展接口与调用约定](extensions.md) |
| 查阅需求、测试方法和验收范围 | [系统规格](../../SPEC.md) · [各版本规格与测试](../../specs/product/README.md) · [验证结果](../../VALIDATION.md) |

## 选择接入层

- 运行内置玩法时使用 [Composition](../../src/app/composition.h)。它负责选择模块、解析谱面和 WAV、读取回放并创建会话。链接 `hrk_composition` 和所需的平台库。
- 自行装配时直接使用 [GameplaySession](../../src/kernel/gameplay/session.h)。链接 `hrk_runtime`、自己的玩法和后端。单独使用节拍转换还需链接 `hrk_timeline`。
- 编写模块时依赖 `hrk_game_api`，编写后端时依赖 `hrk_platform_api`。两者均可使用 `hrk_render_api`。各目标通过 CMake 传递 `src/` 包含目录，依赖关系见[构建定义](../../CMakeLists.txt)。

## 示例：录制一次点击，再以不同帧间隔回放

准备 CMake 3.20 以上、C++17 编译器和 Node.js。以下命令在 HRK 仓库根目录执行。将两段代码分别保存到 `build/hrk-example/main.cpp` 和 `build/hrk-example/CMakeLists.txt`。工作目录决定相对资源路径。

```cpp
#include "app/composition.h"
#include "kernel/resource/resource.h"
#include "platform/headless/headless.h"
#include <iostream>

int main() {
  using namespace hrk;
  try {
    NativeFileSystem fs;
    const auto text = fs.read("tests/data/charts/simple_sequence.json");
    const std::string chart(text.begin(), text.end());
    const auto wav = fs.read("tests/data/audio/short_test.wav");
    FakeAudioBackend audio;
    Composition app(audio);  // 默认 reference
    auto& s = app.session();
    auto check = [] (Error e) { require(e == Error::Ok, e); };
    auto run = [&] (RuntimeMode mode, const std::vector<uint8_t>& bytes) {
      check(app.load(chart, wav, mode, bytes));
      check(s.start(0));
      if (mode == RuntimeMode::Play) {
        // 120 BPM，第 1 拍在 500 ms。事件使用模拟主机时钟。
        check(s.push({7, InputPhase::Down, {0.25f, 0.5f}, 500 * ms}));
        check(s.push({7, InputPhase::Up,   {0.25f, 0.5f}, 520 * ms}));
      }
      const TimeNs step = (mode == RuntimeMode::Play ? 16 : 9) * ms;
      while (s.state() == SessionState::Playing) {
        audio.advance(step);
        check(s.update());
      }
      require(s.state() == SessionState::Finished &&
              s.faultCause() == FaultCause::None, Error::BackendFailure);
    };
    run(RuntimeMode::Play, {});
    const auto expected = s.judgments();  // 下一次 load 前复制
    const auto bytes = serializeReplay(s.replay());
    run(RuntimeMode::Replay, bytes);
    const auto result = s.score();
    if (s.judgments() != expected || result.perfect != 1 || result.miss != 3)
      return 2;
    std::cout << result.value << " " << result.perfect << " " << result.miss << "\n";
    return 0;
  } catch (const std::exception& e) {
    std::cerr << e.what() << "\n";
    return 1;
  }
}
```

```cmake
cmake_minimum_required(VERSION 3.20)
project(hrk_example LANGUAGES CXX)
add_subdirectory("${HRK_ROOT}" hrk)
add_executable(play_replay main.cpp)
target_compile_features(play_replay PRIVATE cxx_std_17)
target_link_libraries(play_replay PRIVATE hrk_composition hrk_platform_headless)
if(MSVC)
  target_compile_options(play_replay PRIVATE /utf-8)
endif()
```

```powershell
cmake -S build/hrk-example -B build/hrk-example-out -G "Visual Studio 17 2022" -A x64 "-DHRK_ROOT=$($PWD.Path)"
cmake --build build/hrk-example-out --config Release --target play_replay
./build/hrk-example-out/Release/play_replay.exe
```

输出 `100 1 3` 依次为总分、PERFECT 数和 MISS 数。[示例谱面](../../tests/data/charts/simple_sequence.json)有四个音符，程序只击中第一个。两次运行分别按 16 ms 和 9 ms 推进，比较每条判定的对象、类型、目标时间、输入时间和误差。返回码 1 表示发生异常，2 表示判定或计数与预期不符。

## 换成实际设备

1. 先创建音频后端和进度监测时钟，再创建 `Composition app(audio, &progressClock)`。设备音频自行推进，移除示例中的 `audio.advance()`。
2. 用同一单调时钟域的当前纳秒值调用 `start(host)`。在每次 `update()` 前交付已收到的事件，保留触摸发生时间。示例预先排入两个未来事件仅适合已知时序的主机测试。
3. 使用 `render(output, host)` 绘制，分别检查更新和绘制的返回值。设备切后台时处理暂停结果，恢复时重建时间锚点。参考 [Harmony 后端](../../src/platform/harmony/backend.cpp)及[设备步骤](../../tests/DEVICE.md)。
4. 保存录制时对 `serializeReplay(s.replay())` 的结果调用 `NativeFileSystem::write`。写入会截断目标文件，请为每次运行选择独立路径。
