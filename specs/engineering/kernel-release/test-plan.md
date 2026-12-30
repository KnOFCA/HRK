# 验证计划
| 测试 | 验收 | 方法 |
|---|---|---|
| ENG-KERNEL-RELEASE-TEST-001 | ENG-KERNEL-RELEASE-AC-001 | git merge-base --is-ancestor、git diff、git ls-files 和相对链接检查 |
| ENG-KERNEL-RELEASE-TEST-002 | ENG-KERNEL-RELEASE-AC-002 | CMake Release 构建，另用 add_subdirectory 编译和执行指南示例 |
