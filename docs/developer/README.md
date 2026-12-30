# HRK 内核开发指南

[构建说明](../../README.md) · [会话 API](session.md) · [扩展接口](extensions.md)

## 用时间轴验证接入

将 HRK 放在示例工程的 `third_party/hrk` 下，在工程根目录保存以下两个文件。该示例无需音频设备或谱面文件。

**CMakeLists.txt**

```cmake
cmake_minimum_required(VERSION 3.20)
project(hrk_example LANGUAGES CXX)
add_subdirectory(third_party/hrk)
add_executable(example main.cpp)
target_link_libraries(example PRIVATE hrk_runtime hrk_timeline)
```

**main.cpp**

```cpp
#include "kernel/gameplay/session.h"
#include "kernel/timeline/timeline.h"
#include <iostream>

int main() {
  const hrk::TimingMap map({{0, 120}, {4, 60}});
  const auto t = map.beatToTime(5);
  std::cout << t / hrk::ms << " ms\n";
  return t == 3000 * hrk::ms && map.timeToBeat(t) == 5 ? 0 : 1;
}
```

按[构建说明](../../README.md)在示例工程根目录执行两条命令。运行 `build/example`（Visual Studio 下为 `build/Release/example.exe`）。前四拍按 120 BPM 耗时两秒，下一拍按 60 BPM 耗时一秒，输出应为 `3000 ms`。仅使用 [TimingMap](../../src/kernel/timeline/timeline.h) 时只需链接 `hrk_timeline`。

## 创建一局游戏

1. 按[扩展接口](extensions.md)实现 `IGameModule` 和 `IAudioBackend`。独立开发玩法和后端时可分别链接 `hrk_game_api` 和 `hrk_platform_api`，两者都传递 `hrk_render_api`。
2. 让玩法编译只读谱面，准备 PCM 数据。用玩法、音频后端及可选的进度监测时钟构造 [GameplaySession](../../src/kernel/gameplay/session.h)。这些对象应比会话存活更久。
3. 调用 `load` 并检查返回值。成功后用单调时钟的纳秒时间调用 `start(host)`。每帧先用 `push` 提交带原始时间戳的输入，再调用 `update()` 和 `render(output, host)`。每次调用都要检查错误。
4. 结束后检查状态和故障原因。在下一次加载前用 `serializeReplay` 保存录制。回放时用同一谱面和规则版本，以 Replay 模式加载。详见[会话 API](session.md)。
