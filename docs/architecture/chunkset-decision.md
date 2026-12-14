# Phase C ChunkSet 决策

**决策日期：2026-12-01；结论：不触发，不实施 `20261201_0005_optional_chunk_sets.py`。**

当前 Standard 与 Adaptive 每个 IndexVersion 只有一套主 Chunk；QA 双路、small-to-big/parent-child 尚无已批准 ADR 或同索引生产需求。Phase B 已满足跨索引切块隔离和独立回滚，跨索引复用不是 ChunkSet 的触发理由。

只有下列任一需求成立才可重开决策：

1. 一个 IndexVersion 同时包含 main、QA、parent-child 等多套 Chunk；或
2. 切块集合需要独立构建、校验、发布、清理和重试生命周期。

届时新 ADR 必须包含质量、存储、迁移和运维成本对照，并原子替换三类部分唯一约束：Legacy 谓词增加 `chunk_set_id IS NULL`；Phase B 同样排除 ChunkSet；Phase C 使用 `(chunk_set_id, document_version_id, ordinal)`，同时保证 `(index_version_id, kind)` 唯一。不得在当前迁移上叠加一个非原子“备用字段”。
