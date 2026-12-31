---
id: ENG-KERNEL-RELEASE
legacy_ids: []
title: 内核发布分支
domain: engineering
spec_status: Approved
approval: Approved
approver: 当前会话用户
approval_date: 2026-12-31
approval_evidence: 用户于 2026-12-30 要求分离开发与内核发布分支，随后明确要求将 MITNC-1.0 协议同步到 master 并提交、推送两个分支
implementation_status: Complete
validation_status: PASS
release_status: NotAccepted
canonical_spec: specs/engineering/kernel-release/spec.md
requirements_version: 2
---

# 内核发布分支

维护者从干净的开发提交生成供 C++ 宿主接入的源码树。分支冲突或输入缺失时停止，不覆盖已有引用。构建失败时不发布。

| 需求 | 内容 | 优先级 |
|---|---|---|
| ENG-KERNEL-RELEASE-REQ-001 | dev 保留完整项目，master 只交付原有内核、接口、构建配置、接入文档和项目许可证 | P0 |
| ENG-KERNEL-RELEASE-REQ-002 | 宿主通过 CMake 接入，无需应用、Node 或设备 SDK，不改变 C++ 行为 | P0 |

| 验收 | 需求 | 判定 |
|---|---|---|
| ENG-KERNEL-RELEASE-AC-001 | ENG-KERNEL-RELEASE-REQ-001 | dev 包含原提交，master 的 src/kernel、src/interface 和根目录 LICENSE 与 dev 一致，其他路径仅限根构建和 Git 配置、README 和 docs/developer，文档本地链接有效 |
| ENG-KERNEL-RELEASE-AC-002 | ENG-KERNEL-RELEASE-REQ-002 | 独立构建成功，外部工程链接会话与时间轴并运行示例成功 |

审查通过。范围以现有目标依赖为准，覆盖缺失输入和分支冲突，可按树差异和外部构建验证。

Workflow Step 分为 S1 提取、S2 验证和 S3 归档。Action Step S1 生成发布树。Validation Gate S2 要求两项验收均通过。Recording Step S3 在 dev 记录结果。
