# Harmony Rhythm Kernel（HRK）

本项目采用 [MIT + No Claude（MITNC-1.0）](LICENSE)，允许商业使用。第 2 条列明的排除方（包括 Anthropic）不获得许可，转授权和提供项目内容也须遵守该条限制。

HRK 是可嵌入的 C++17 音游内核，负责歌曲时钟、节拍转换、输入排序、会话控制和回放。宿主提供玩法规则、音频输出、输入事件和绘制实现。

## 构建静态库

需要 CMake 3.20 或以上版本和支持 C++17 的编译器。在仓库根目录运行以下命令。

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

## 接入项目

将仓库放在宿主的 `third_party/hrk`，在定义宿主目标 `my_game` 后添加以下配置。

```cmake
add_subdirectory(third_party/hrk)
target_link_libraries(my_game PRIVATE hrk_runtime hrk_timeline)
```

- [开发指南](docs/developer/README.md)提供可运行的节拍转换示例和会话装配步骤。
- [会话 API](docs/developer/session.md)说明输入时间、播放控制、回放格式和错误处理。[演奏计时与音画同步](docs/developer/session.md#演奏计时与音画同步)包含可选呈现预测、校准、诊断与曲尾接入示例。
- [扩展接口](docs/developer/extensions.md)说明如何实现玩法、音频后端和渲染器。

`master` 提供内核源码和接口。参考玩法、平台实现、应用、测试和开发记录保留在 `dev`。
