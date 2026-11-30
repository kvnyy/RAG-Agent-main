from __future__ import annotations

RENTAL_CONTEXT_TERMS = ("租房", "租赁", "出租", "承租", "房源", "押金")
BROAD_RISK_TERMS = (
    "哪些坑", "有啥坑", "有什么坑", "避坑", "陷阱", "套路", "注意事项",
    "哪些风险", "风险有哪些", "要注意什么", "需要注意",
)
RENTAL_RISK_EXPANSION = (
    "租赁 房屋 产权 出租资格 房源 核验 押金 退还 "
    "额外费用 违约金 费用 单方 维修 转租 退租 风险 "
    "清洁费 不退 不得异议 风险信号 复核重点 修改建议"
)


def is_broad_rental_risk_question(question: str) -> bool:
    return any(term in question for term in RENTAL_CONTEXT_TERMS) and any(
        term in question for term in BROAD_RISK_TERMS
    )


def expand_rental_risk_query(question: str) -> str:
    if not is_broad_rental_risk_question(question):
        return question
    return f"{question} {RENTAL_RISK_EXPANSION}"
