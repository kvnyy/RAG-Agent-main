"""RQ3: targeted evidence follow-up, with distinct incomplete and unavailable outcomes."""

import re

from ..common.evidence import Role
from ..verification.verification import assess

ARMS = ("single", "fixed", "targeted")
ANCHOR = re.compile(r"(?:[A-Za-z_][A-Za-z0-9_]{1,99}|[A-Za-z]+-\d+(?:\.\d+)*|\d+(?:\.\d+)+)")


def _anchor_query(gap, evidence):
    anchor = gap["anchor"].strip()
    by_id = {e.id: e for e in evidence}
    if not ANCHOR.fullmatch(anchor):
        return None
    exact = re.compile(rf"(?<![\w.]){re.escape(anchor)}(?![\w.])", re.IGNORECASE | re.ASCII)
    if not any(key in by_id and exact.search(by_id[key].text) for key in gap["anchor_ids"]):
        return None
    return anchor


def run(question, first, route, snapshot, available_roles, retriever, model, arm, *, total_limit, max_rounds=3):
    if arm not in ARMS or len(first) > total_limit or max_rounds < 1:
        raise ValueError("Invalid iteration arm or budget")
    evidence = list(first)
    seen_coordinates = {e.coordinate for e in evidence}
    visited = {(question.casefold(), None)}
    trace, drafts, eligible_claims = [], [], []
    query, role, gained = question, None, [e.id for e in first]
    obligations = set(route.required_roles)
    for round_no in range(1, max_rounds + 1):
        result = assess(model, question, evidence, snapshot, required_roles=route.required_roles)
        drafts.append(result)
        trace.append({"round": round_no, "query": query, "role": role, "new_ids": gained,
                      "candidate_ids": [e.id for e in evidence], "status": result["status"]})
        if result["status"] != "ok":
            reason = "assessment_failed"
            break
        gaps = result["value"]["gaps"]
        trace[-1]["gaps"] = gaps
        all_eligible = bool(result["checks"]) and all(c["state"] != "blocked" for c in result["checks"])
        for claim, check in zip(result["value"]["claims"], result["checks"], strict=True):
            if check["state"] == "needs_semantic_review" and claim not in eligible_claims:
                eligible_claims.append(claim)
        cited = {i for check in result["checks"] for i in check["eligible_ids"]}
        cited_roles = {e.role for e in evidence if e.id in cited}
        ready = all_eligible and not gaps and obligations <= cited_roles
        missing_runtime = Role.RUNTIME not in available_roles and (
            Role.RUNTIME in obligations or any(g["role"] == Role.RUNTIME for g in gaps)
        )
        if arm == "single":
            reason = "single_round"
            break
        if arm == "targeted" and ready:
            reason = "candidate_sufficient"
            break
        other_gaps = [g for g in gaps if g["role"] != Role.RUNTIME]
        other_roles = obligations - cited_roles - {Role.RUNTIME}
        if arm == "targeted" and missing_runtime and all_eligible and not other_gaps and not other_roles:
            reason = "external_record_unavailable"
            break
        if len(evidence) >= total_limit:
            reason = "candidate_budget"
            break
        if round_no == max_rounds:
            reason = "round_budget"
            break
        if arm == "fixed":
            query, role = question, None
        else:
            next_lookup = None
            for gap in gaps:
                gap_role = Role(gap["role"])
                if gap_role not in available_roles:
                    continue
                anchor = _anchor_query(gap, evidence)
                if anchor and (anchor.casefold(), gap_role) not in visited:
                    next_lookup = (anchor, gap_role)
                    break
            if next_lookup is None:
                reason = "no_new_lookup"
                break
            query, role = next_lookup
            visited.add((query.casefold(), role))
        new = []
        for hit in retriever.rank(query):
            candidate = hit.evidence
            if candidate.coordinate in seen_coordinates or (role is not None and candidate.role != role):
                continue
            new.append(candidate)
            seen_coordinates.add(candidate.coordinate)
            if len(new) >= min(route.budget, total_limit - len(evidence)):
                break
        gained = [e.id for e in new]
        trace[-1]["followup"] = {"query": query, "role": role, "new_ids": gained}
        if not new:
            reason = "no_new_evidence"
            break
        evidence.extend(new)
    return {"trace": trace, "drafts": drafts, "stop_reason": reason,
            "candidate_ids": [e.id for e in evidence], "eligible_claims_seen": eligible_claims,
            "scope_note": ("快照清单未提供运行记录；保留可确认部分。" if reason == "external_record_unavailable"
                           else "仅表示候选已满足结构条件，语义待核验。" if reason == "candidate_sufficient"
                           else "未解决的事实本次未查证，不代表资料不存在。")}
