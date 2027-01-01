# 发布树验证

2026-12-30，Windows x64，VS 2022，CMake 3.27.3。基线 09c0b84，master 发布提交 4341776。

- ENG-KERNEL-RELEASE-TEST-001 PASS。dev 保留基线。git diff master dev -- src/kernel src/interface 为空。master 的 32 个文件通过路径清单及 Markdown 相对链接检查。
- ENG-KERNEL-RELEASE-TEST-002 PASS。独立工作树使用 CMake Visual Studio 17 2022 x64 生成并执行 Release 构建。使用 git checkout-index 导出至外部工程 third_party/hrk，提取指南中两段代码并构建，example.exe 输出 3000 ms，退出码 0。
- Git Bash 执行 bash tools/sdd/check.sh 通过。验证范围仅为分支交付和主机接入，未重新验收应用和设备。

## 2027-01-01 演奏计时与音画同步

dev 实现 `03ea3f0`，master `365681e`。Windows x64、Visual Studio 2022，CMake 3.27.3。

- TEST-001 PASS。两个分支均保留各自原有历史。内核、接口和 LICENSE 的 Git 差异为空。发布树 37 个路径符合白名单，37 个相对链接均可解析。
- TEST-002 PASS。独立 Release 构建通过。通过 checkout-index 导出至外部工程 third_party/hrk，再用 add_subdirectory 编译指南示例。初次 MSVC 构建未识别中文注释后的 visual 声明，示例行内注释改为 ASCII 后复测通过。时间轴示例输出 3000 ms，计时示例验证 526 ms 预测、+20 ms 建议和 10 ms 样本年龄，两个进程均退出 0。
- [证据清单](../../../evidence/PROD-TIMING-SYNC/2027-01-01-archive/manifest.json)。未改主分支的构建依赖。
