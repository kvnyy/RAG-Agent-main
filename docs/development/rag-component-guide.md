# RAG 组件开发指南

## 1. 选择端口

先在 `backend/app/rag/contracts/components.py` 选择现有 Reader、Parser、MetadataExtractor、Chunker、PreProcessor、Retriever、PostProcessor 或 Generator 端口。模型与存储使用各自端口，不要伪装成 Pipeline Stage。只有当输入/输出契约确实不足时才新增版本化端口；组件不得导入 Application、Infrastructure、具体模型 SDK 或全局 Container。

## 2. 实现与注册

在对应 `rag/<pipeline>/` 子目录实现纯组件，在 `infrastructure/container.py::_register_components` 组合适配器：

```python
registry.register(
    ComponentDescriptor(
        kind="parser", name="acme", contract_version="1.0", version="1.0",
        config_schema={
            "type": "object",
            "required": ["strict"],
            "properties": {"strict": {"type": "boolean"}},
            "additionalProperties": False,
        },
        description="Example parser",
    ),
    lambda config: AcmeParser(strict=config["strict"]),
)
parser = registry.resolve("parser", "acme", {"strict": True})
```

当前支持的配置类型为 string/integer/number/boolean/object/array，校验 required、additionalProperties 和基础类型；不要声称它是完整 JSON Schema 引擎。重复 kind/name、未知契约版本、缺字段或类型错误会在构建前失败。`replace=True` 仅限测试或明确兼容替换。

## 3. 测试与 Fake

1. 先写 `tests/platform/components/` 契约测试：正常输入、空输入、非法配置、错误传播；模型与外部服务使用 Fake。
2. 在 `tests/platform/pipelines/` 验证组件接入后的顺序、输出 Provenance/Trace，不改变既有 API/SSE 测试。
3. Fake 必须实现同一 Protocol，覆盖超时、部分失败和显式降级；权限由 Application/ResolvedScope 测试，不让 Retriever 查 Repository 扩大范围。
4. 运行 `pytest tests/platform/components tests/platform/pipelines -q`、Ruff 和 Import Linter。

## 4. Trace 与替换

使用 `TraceRecorder.record()` 记录 kind/name/version、配置哈希、输入输出数量、耗时和 fallback；敏感键会被 redact，但不要传入正文、Prompt 或密钥。Indexing 还需记录 Manifest/产物计数，Generation 保留 `context_evidence_ids` 与 `used_evidence_ids`。

替换步骤：注册新名称 → 用相同 Fake/黄金夹具对照 → 在新 Config Profile 中显式选择 → 构建新 IndexVersion（Embedding/Chunk 不得原地改写）→ 检查 Trace 和质量基线 → 激活；回滚时激活旧 IndexVersion。禁止在组件内读取环境秘密，Secret 由组合根的既有加密配置解析器注入。
