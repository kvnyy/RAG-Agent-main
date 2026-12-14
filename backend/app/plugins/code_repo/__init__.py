"""代码仓库接手问答域（code_repo）插件，平台当前唯一内置业务域。

面向公开 GitHub Python 仓库的项目接手问答，不进入 domain/application
公共层，只通过 RagStage 契约与插件注册表接入。

模块划分对应开题定稿的三个支撑模块：
- router：结构感知查询分析与三路径路由（RQ1/H1）；
- parsers + openwiki：知识库构建与证据单元切分（RQ2 的数据基础）；
- bm25_retriever / stages：混合检索、证据去噪与 IRCoT 多步检索的挂载点（RQ2/RQ3）。

OpenWiki 只通过 openwiki.adapter 的容错契约接入；工具缺失或输出不符时
退回“源码 + 原有文档”两源知识库（开题定稿的时间盒退路）。
"""

from .evidence import CodeEvidenceUnit, CodeLocator, SourceType, UnitStatus
from .pack import CodeRepoPack

__all__ = [
    "CodeEvidenceUnit",
    "CodeLocator",
    "SourceType",
    "UnitStatus",
    "CodeRepoPack",
]
