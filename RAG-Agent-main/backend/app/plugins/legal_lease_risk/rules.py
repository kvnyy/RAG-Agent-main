from __future__ import annotations

import re
from typing import Any

RULES = [
    (
        re.compile(r"押金.{0,12}([一二三四五六七八九十0-9]+)\s*个月租金"),
        "押金可能超过常见上限",
        "high",
    ),
    (re.compile(r"违约金.{0,16}(\d+)%"), "违约金比例需要结合合同总价核验", "high"),
    (re.compile(r"押金(?:不予退还|不退)"), "押金无条件不退可能显失公平", "high"),
    (re.compile(r"最终解释权.{0,8}甲方"), "单方最终解释权通常不利于承租方", "high"),
    (re.compile(r"(?:甲醛|空气质量).{0,20}(?:自行|乙方).{0,8}(?:检测|承担)"), "环境检测责任被转嫁", "high"),
]


def scan_clause(text: str) -> list[dict[str, Any]]:
    findings: list[dict[str, Any]] = []
    for pattern, reason, severity in RULES:
        match = pattern.search(text)
        if match:
            findings.append(
                {
                    "severity": severity,
                    "reason": reason,
                    "matched_text": match.group(0),
                }
            )
    return findings
