# 2026-09-19 文档迁移任务与验收条件

以下条件仅适用于清理旧代码后的迁移时点。详见[迁移映射](../migration/SDD_ARCHITECTURE_MIGRATION.md)。

## 文档迁移（历史）

用户于 2026-09-19 明确要求：“按照harmony-agent-template下的模板重构HRK项目文档，移除HRK下现有代码”。授权范围为文档迁移和旧代码清理。

| 工作 | 验收依据 | 状态 |
|---|---|---|
| 保存原始需求和历史证据 | 迁移记录的快照哈希 | DONE |
| 建立系统文档、五件套和索引 | 模板结构与链接检查 | DONE |
| 移除旧代码、CI、构建配置与产物 | 迁移清单中路径不存在 | DONE |
| 检查并记录结果 | VALIDATION 实际命令 | DONE |

## 文档迁移验收

1. 原始需求、旧文档及已有证据保留快照并校验 SHA-256；迁移不丢失原 TC 编号。
2. 系统文档、功能五件套、三领域入口、模板治理工具齐全，相对链接全部有效。
3. 旧 app、core、tools 中的 HRK 脚本、CI、CMake、格式配置、out 与 .hvigor 已移除；src / tests 只有说明。
4. 当前产品状态明确为 NotStarted / NotRun / NotAccepted，历史证据单独标记。
5. 在 HRK 根目录执行 `bash tools/sdd/check.sh`，覆盖 lint、链接、provenance、工具自测、必需文件及模板演练。
