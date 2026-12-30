"""RQ1: decide which source roles to search before ranking passages."""

import re
from collections.abc import Iterable
from dataclasses import dataclass

from .evidence import Role
from .retrieval import Hit


@dataclass(frozen=True, slots=True)
class Route:
    mode: str
    required_roles: tuple[Role, ...]
    budget: int
    quotas: dict[Role, int]
    initial_depth: int
    signal: str


def plan(question: str, budget: int = 5) -> Route:
    if budget < 1:
        raise ValueError("Candidate budget must be positive")
    q = question.strip().lower()
    project_signal = re.search(r"本项目|本机|这台|该设备|本固件|本型号|某次|实际|符合|一致|实现|源码|[a-z]+_[a-z_]+", q)
    if not project_signal and re.fullmatch(r"(?:请解释|请问)?(?:什么是|何谓)(?:倒计时器|状态机|定时器|看门狗|中断|crc)[？?。]?", q):
        return Route("direct", (), budget, {}, 0, "generic_concept")
    roles = []
    signals = {
        Role.REQUIREMENT: r"需求|规范|要求|规定|条款|符合|一致|合规|是否满足",
        Role.PROTOCOL: r"协议|报文|帧格式|寄存器|字段|字节",
        Role.CODE: r"源码|代码|实现|函数|分支|变量|赋值|设定|执行|符合|一致|合规|是否满足|[a-z]+_[a-z_]+",
        Role.RUNTIME: r"实测|日志|现场|某次|这次实际|实际耗时|实际持续",
        Role.DOC: r"手册|说明书|操作说明|使用说明",
    }
    for role, pattern in signals.items():
        if re.search(pattern, q):
            roles.append(role)
    if not roles:
        roles = [Role.CODE, Role.DOC]
    share, extra = divmod(budget, len(roles))
    return Route("retrieve", tuple(roles), budget, {r: share + (i < extra) for i, r in enumerate(roles)},
                 1, "source_roles")


def select(ranking: Iterable[Hit], route: Route, *, global_baseline: bool = False) -> tuple[Hit, ...]:
    if route.mode == "direct" and not global_baseline:
        return ()
    retained, seen, used = [], set(), {}
    for hit in ranking:
        item = hit.evidence
        if item.coordinate in seen or item.role == Role.WIKI:
            continue
        if not global_baseline and used.get(item.role, 0) >= route.quotas.get(item.role, 0):
            continue
        retained.append(hit)
        seen.add(item.coordinate)
        used[item.role] = used.get(item.role, 0) + 1
        if len(retained) == route.budget:
            break
    return tuple(retained)
