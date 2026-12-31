"""三个研究模块共用的证据记录与来源角色定义。"""

from dataclasses import dataclass
from enum import StrEnum
from hashlib import sha256


class Role(StrEnum):
    """来源角色枚举，值与快照清单、路由输出及实验记录中的字符串一致。

    CODE 表示固件源码；REQUIREMENT 表示需求或规范；PROTOCOL 表示通信协议；
    DOC 表示手册等一般文档；RUNTIME 表示运行日志或实测记录；WIKI 表示知识库材料。
    保持字符串枚举可让角色直接参与 JSON/模型数据交互，同时提供统一的成员校验。
    """

    CODE = "code"
    REQUIREMENT = "requirement"
    PROTOCOL = "protocol"
    DOC = "doc"
    RUNTIME = "runtime"
    WIKI = "wiki"


@dataclass(frozen=True, slots=True)
class Evidence:
    """描述一个可定位、可引用的证据片段。

    `snapshot`、`source_id`、`path` 与 `unit/start/end` 共同确定片段来源和范围；
    `role`、`revision`、`release`、`conditions` 保存来源身份及适用上下文；`text`
    是检索和核验所用正文。`symbol`、`section` 是面向代码/Markdown 的检索提示，
    `locator_kind` 记录坐标如何生成（例如函数范围或回退行窗口）。

    该对象不 可变，避免检索、迭代或验证阶段意外改变坐标和证据内容。字段顺序、
    `coordinate`、`id` 与 `record()` 的格式属于实验数据接口，应保持稳定。
    """

    snapshot: str
    source_id: str
    path: str
    role: Role
    revision: str
    release: str | None
    unit: str
    start: int
    end: int
    text: str
    symbol: str = ""
    section: str = ""
    conditions: tuple[str, ...] = ()
    locator_kind: str = "lines"

    @property
    def coordinate(self) -> tuple:
        """返回片段的确定性位置键，不包含正文以便定位同一坐标的重复块。

        元组顺序固定为快照、来源 ID、相对路径、坐标单位、起始位置和结束位置；
        检索去重及同分排序都依赖此顺序，因此不要随意增删或调整元素。
        """
        return (self.snapshot, self.source_id, self.path, self.unit, self.start, self.end)

    @property
    def id(self) -> str:
        """为证据生成稳定短 ID，供候选结果、引用和迭代过程交叉关联。

        哈希输入由位置键、来源 revision 和正文组成；截取 SHA-256 前 20 位，
        并加 `E-` 前缀。改变输入字段或编码方式会改变实验产物中的引用 ID。
        """
        return "E-" + sha256(repr((self.coordinate, self.revision, self.text)).encode()).hexdigest()[:20]

    def record(self, *, include_text: bool = True) -> dict:
        """将证据转换为 JSON 友好的实验记录字典。

        `include_text=False` 用于仅需展示候选来源和坐标的紧凑输出；默认保留正文，
        供验证阶段把证据原文提供给模型。两种模式的其余字段完全相同，以保证
        评分和下游读取代码能稳定识别记录结构。

        参数：
            include_text: 是否在结果中包含 Evidence 正文。

        返回：
            包含固定 provenance/坐标字段以及可选 `text` 字段的字典。
        """
        result = {
            "id": self.id,
            "snapshot": self.snapshot,
            "source_id": self.source_id,
            "role": self.role,
            "path": self.path,
            "revision": self.revision,
            "release": self.release,
            "unit": self.unit,
            "start": self.start,
            "end": self.end,
            "symbol": self.symbol,
            "section": self.section,
            "conditions": self.conditions,
            "locator_kind": self.locator_kind,
        }
        if include_text:
            result["text"] = self.text
        return result
