"""RQ1: decide whether and which source roles to search before ranking passages."""

import re
from collections.abc import Iterable
from dataclasses import dataclass

from .evidence import Role
from .retrieval import Hit

THREE_WAY = ("direct", "single_hop", "multi_hop")
ARMS = ("fixed_single_round", "heuristic_routed", "adaptive_rag_3way", "rowen_trigger")
SOURCE_ARMS = {"heuristic_routed", "adaptive_rag_3way"}

PROJECT_SIGNAL = re.compile(
r"本项目|本机|这台|该设备|本固件|本型号|某次|实际|符合|一致|实现|源码|[a-z]+_[a-z_]+"
)
GENERIC_DIRECT = re.compile(
r"(?:请解释|请问)?(?:什么是|何谓)(?:倒计时器|状态机|定时器|看门狗|中断|crc)[？?。]?"
)
ROLE_SIGNALS = {
	Role.REQUIREMENT: r"需求|规范|要求|规定|条款|符合|一致|合规|是否满足",
	Role.PROTOCOL: r"协议|报文|帧格式|寄存器|字段|字节|指令",
	Role.CODE: r"源码|代码|实现|函数|分支|变量|赋值|设定|执行|符合|一致|合规|是否满足|[a-z]+_[a-z_]+",
	Role.RUNTIME: r"实测|日志|现场|某次|这次实际|实际耗时|实际持续",
	Role.DOC: r"手册|说明书|操作说明|使用说明",
}
MULTI_HOP_SIGNALS = re.compile(
r"调用链|调用路径|被谁调用|被哪些|先.{0,16}再|然后.{0,12}(?:定位|查|实现)|"
r"根据.{0,20}(?:定义|需求|规格|协议).{0,20}(?:定位|找到|查找|实现)|"
r"需求.{0,16}(?:对应|实现|落在|由哪|定位)|协议.{0,16}(?:对应|处理|解析|由哪)"
)


@dataclass(frozen=True, slots=True)
class Route:
	mode: str
	required_roles: tuple[Role, ...]
	budget: int
	quotas: dict[Role, int]
	initial_depth: int
	signal: str


def _is_generic_direct(question: str) -> bool:
	q = question.strip().lower()
	return not PROJECT_SIGNAL.search(q) and bool(GENERIC_DIRECT.fullmatch(q))


def _roles(question: str) -> tuple[Role, ...]:
	q = question.strip().lower()
	roles = tuple(role for role, pattern in ROLE_SIGNALS.items() if re.search(pattern, q))
	return roles or (Role.CODE, Role.DOC)


def _quotas(roles: tuple[Role, ...], budget: int) -> dict[Role, int]:
	share, extra = divmod(budget, len(roles))
	return {role: share + (i < extra) for i, role in enumerate(roles)}


def plan(question: str, budget: int =5) -> Route:
	"""Deterministic direct-vs-retrieve heuristic used as the project baseline."""
	if budget <1:
		raise ValueError("Candidate budget must be positive")
	if _is_generic_direct(question):
		return Route("direct", (), budget, {},0, "generic_concept")
	roles = _roles(question)
	return Route("single_hop", roles, budget, _quotas(roles, budget),1, "source_roles")


def adaptive_plan(question: str, budget: int =5) -> Route:
	"""Deterministic three-way route baseline: direct, single-hop or multi-hop."""
	if budget <1:
		raise ValueError("Candidate budget must be positive")
	if _is_generic_direct(question):
		return Route("direct", (), budget, {},0, "generic_concept")
	roles = _roles(question)
	if MULTI_HOP_SIGNALS.search(question.strip().lower()):
		return Route("multi_hop", roles, budget, _quotas(roles, budget),2, "complexity_cue")
	return Route("single_hop", roles, budget, _quotas(roles, budget),1, "source_roles")


def rowen_plan(question: str, budget: int =5) -> Route:
	"""Binary direct-vs-retrieve trigger; never claims a hop count or source roles."""
	if budget <1:
		raise ValueError("Candidate budget must be positive")
	if _is_generic_direct(question):
		return Route("direct", (), budget, {},0, "rowen_trigger")
	return Route("single_hop", (), budget, {},1, "rowen_trigger")


def route_for(arm: str, question: str, budget: int =5) -> Route:
	if arm == "fixed_single_round":
		return Route("single_hop", (), budget, {},1, "always_retrieve")
	if arm == "heuristic_routed":
		return plan(question, budget)
	if arm == "adaptive_rag_3way":
		return adaptive_plan(question, budget)
	if arm == "rowen_trigger":
		return rowen_plan(question, budget)
	raise ValueError(f"Unknown routing arm: {arm}")


def predicted_route(arm: str, route: Route) -> str | None:
	"""Three-way label reported by an arm; None when the arm is not three-way."""
	if arm == "fixed_single_round":
		return "single_hop"
	if arm == "rowen_trigger":
		return None
	return route.mode


def predicted_roles(arm: str, route: Route) -> list[str] | None:
	"""Predicted required source roles; None when the arm does not predict roles."""
	if arm not in SOURCE_ARMS:
		return None
	return [role.value for role in route.required_roles]


def select(ranking: Iterable[Hit], route: Route, *, global_baseline: bool = False) -> tuple[Hit, ...]:
	if route.mode == "direct" and not global_baseline:
		return ()
	retained, seen, used = [], set(), {}
	for hit in ranking:
		item = hit.evidence
		if item.coordinate in seen or item.role == Role.WIKI:
			continue
		if not global_baseline and used.get(item.role,0) >= route.quotas.get(item.role,0):
			continue
		retained.append(hit)
		seen.add(item.coordinate)
		used[item.role] = used.get(item.role,0) +1
		if len(retained) == route.budget:
			break
	return tuple(retained)
