# 四条 Pipeline 验证记录

日期：2026-12-01

## 已执行

- `python -m pytest tests/platform/pipelines -q`：四条 Pipeline 独立测试通过。
- `python -m pytest tests/platform/test_api_flow.py tests/platform/pipelines/test_index_lifecycle.py -q`：12 passed。
- `python -m pytest tests/platform -q`：86 passed（随后新增 2 个索引生命周期测试并单独通过）。
- `python -m ruff check backend/app tests/platform scripts/capture_rag_baseline.py --config backend/pyproject.toml`：通过。
- `lint-imports backend/pyproject.toml`：4 kept，0 broken；2 个已登记旧插件例外。
- 在临时 SQLite 数据库执行 `python -m alembic -c backend/alembic.ini upgrade head` 和 `current`：head 为 `20261201_0002`。

## 固定输入与输出

- Ingestion：固定 RawDocument 输入，输出带 Block、Metadata、Canonical hash 的 CanonicalDocument；无索引写入。
- Indexing：固定 DocumentVersion/Canonical hash/Profile，输出隔离 Chunk ID、Vector/Lexical artifact 与 Manifest；输入漂移和数量错误被拒绝。
- Retrieval：固定候选验证 fuse/rank/filter/expand/candidate_limit、空结果、部分超时和 Legacy RRF 去重。
- Generation：固定 EvidenceSet/Fake ChatModel 验证 Token 预算、used_evidence_ids、Citation、direct 和流式取消。
- 组合：上传→解析→共享 Chunk 兼容索引→激活→检索→生成；A/B 回滚后旧共享 Chunk 仍可水化。

## 兼容与授权

OpenAPI 快照、SSE/Legacy fixtures、现有 API flow 与跨范围资源测试通过。ScopeResolver 是 Standard 新路径的唯一范围解析入口。

## 未执行

- 真实 PostgreSQL、Qdrant、MinIO、Celery/Redis 矩阵。
- 生产模型质量、成本与吞吐测试。
- Phase B 多切块配置和 Phase C ChunkSet（后续 US5/条件门禁）。
