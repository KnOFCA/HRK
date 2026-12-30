# 发布树验证

2026-12-30，Windows x64，VS 2022，CMake 3.27.3。基线 09c0b84，master 发布提交 4341776。

- ENG-KERNEL-RELEASE-TEST-001 PASS。dev 保留基线。git diff master dev -- src/kernel src/interface 为空。master 的 32 个文件通过路径清单及 Markdown 相对链接检查。
- ENG-KERNEL-RELEASE-TEST-002 PASS。独立工作树使用 CMake Visual Studio 17 2022 x64 生成并执行 Release 构建。使用 git checkout-index 导出至外部工程 third_party/hrk，提取指南中两段代码并构建，example.exe 输出 3000 ms，退出码 0。
- Git Bash 执行 bash tools/sdd/check.sh 通过。验证范围仅为分支交付和主机接入，未重新验收应用和设备。
