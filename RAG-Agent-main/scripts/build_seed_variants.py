#!/usr/bin/env python3
"""Generate the second-round QA and conflict seed datasets from curated rules.

These are not presented as authoritative gold data. Every record carries an
explicit review status and resolves to a local article-level law record.
"""

from __future__ import annotations

import json
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
CORPUS = ROOT / "data" / "legal_corpus"
QA_PATH = CORPUS / "04_qa" / "seed_qa_round2.jsonl"
CONFLICT_PATH = CORPUS / "05_conflicts" / "seed_conflicts_round2.jsonl"


def basis(*items: tuple[str, str]) -> list[dict[str, str]]:
    return [{"law_id": law_id, "article": article} for law_id, article in items]


QA_ROWS = [
    ("qa_late_rent_one_day", "迟交一天租金，房东就能立即解除合同并换锁吗？", "通常不能立即换锁或强制腾退。承租人无正当理由迟延付租，出租人应先催告其在合理期限内支付；逾期仍不支付才可依法解除。自力换锁还可能引发治安、侵权和损失赔偿责任。", ["欠租", "解除权", "自力救济"], "high", basis(("civil_code_2020", "第七百二十二条"), ("housing_rental_regulation_2025", "第十二条"))),
    ("qa_no_eviction_by_cutoff", "房东可以停水停电逼欠租租客搬走吗？", "不可以把停水停电当作强制腾退工具。出租人应通过书面催告、协商、调解、仲裁或诉讼处理欠租；非法断供造成不能使用的，出租人可能无权主张相应期间租金，并需赔偿扩大损失。", ["欠租", "断水断电", "强制腾退"], "high", basis(("housing_rental_regulation_2025", "第十二条"), ("civil_code_2020", "第七百零八条"))),
    ("qa_no_agreed_rent_due", "合同没写租金应在每月几号交，怎么确定支付时间？", "先按补充协议、合同解释和交易习惯确定；仍不能确定的，依法律规定处理。为避免争议，最好在退租前补签明确的支付日期、逾期宽限和催告方式。", ["租金", "付款期限", "合同缺项"], "medium", basis(("civil_code_2020", "第七百二十一条"))),
    ("qa_normal_wear_no_deposit_deduction", "正常居住造成的墙面轻微磨损，房东能从押金里全扣吗？", "不能仅凭正常使用产生的合理损耗扣款。承租人按约定方法或房屋性质使用，造成合理损耗的，不承担赔偿责任。押金扣减应针对合同约定情形和可证明的实际损失。", ["押金", "正常损耗", "退租验收"], "high", basis(("civil_code_2020", "第七百一十条"), ("housing_rental_regulation_2025", "第十条"))),
    ("qa_tenant_damage_liability", "租客忘关水龙头导致地板泡坏，房东能否索赔？", "可以。承租人未尽合理保管和注意义务造成房屋或设施损坏的，应承担维修、更换或赔偿责任。赔偿范围应限于可证明的实际损失，并考虑设备折旧和因果关系。", ["损坏赔偿", "保管义务", "押金扣减"], "high", basis(("civil_code_2020", "第七百一十四条"), ("housing_rental_regulation_2025", "第十一条"))),
    ("qa_improvement_without_consent", "租客自费装修后要求房东补偿，是否一定支持？", "不一定。经出租人同意改善或增设他物的，才依法讨论补偿；未经同意擅自装修的，出租人可以要求恢复原状或赔偿损失。建议在装修前书面约定范围、费用、拆除和期满归属。", ["装修", "增设设施", "恢复原状"], "high", basis(("civil_code_2020", "第七百一十五条"))),
    ("qa_cohabitant_after_death", "住房承租人去世后，共同居住的人能继续租吗？", "可以按照原租赁合同继续租赁。出租人不能仅因原承租人死亡当然终止合同；实际操作中应核验共同居住关系、身份和原合同履行情况。", ["共同居住人", "承租人死亡", "合同继续"], "medium", basis(("civil_code_2020", "第七百三十二条"))),
    ("qa_subtenant_pay_rent", "主租客欠租，次承租人可以直接替其向房东付租吗？", "可以。次承租人可以代承租人支付欠付租金和违约金，并在其应付租金范围内抵扣；超过应付部分可向承租人追偿。但转租合同对出租人不具约束力的情形除外。", ["转租", "次承租人", "代付租金"], "high", basis(("civil_code_2020", "第七百一十九条"))),
    ("qa_sublease_beyond_remaining_term", "转租合同期限超过主合同剩余租期，超过部分怎么处理？", "超过部分原则上对出租人不具有法律约束力，但出租人与承租人另有约定的除外。次承租人应重点核对主合同剩余期限，不能只与二房东签约。", ["转租", "剩余租期", "二房东"], "high", basis(("civil_code_2020", "第七百一十七条"))),
    ("qa_third_party_claim", "第三个人主张房屋权利，导致租客不能正常住，怎么办？", "因第三人主张权利导致承租人不能使用收益的，可请求减少或不支付租金，并及时通知出租人。是否能解除合同还要结合无法使用程度、持续时间和证据判断。", ["权属争议", "第三人主张", "减租"], "high", basis(("civil_code_2020", "第七百二十三条"), ("civil_code_2020", "第七百二十四条"))),
    ("qa_house_seized", "房屋被法院查封，租客能解除合同吗？", "若查封扣押并非因承租人原因且导致房屋无法使用，承租人可解除合同。若查封不影响实际使用，则需结合合同目的和影响程度判断。", ["查封", "无法使用", "解除权"], "high", basis(("civil_code_2020", "第七百二十四条"))),
    ("qa_house_destroyed", "房屋因火灾部分毁损，租客还需要按原额付租吗？", "若毁损不可归责于承租人，可请求按影响程度减少或不付租金；若合同目的不能实现，可解除合同。因承租人过错导致毁损的，则另按过错和损害承担处理。", ["毁损灭失", "减租", "合同目的"], "high", basis(("civil_code_2020", "第七百二十九条"))),
    ("qa_auction_notice", "房东拍卖出租房，租客有什么程序性权利？", "出租人委托拍卖租赁房屋的，应在拍卖五日前通知承租人。承租人未参加拍卖的，视为放弃优先购买权。", ["拍卖", "优先购买权", "通知"], "medium", basis(("civil_code_2020", "第七百二十七条"))),
    ("qa_owner_change_lease_survives", "租期内房屋赠与他人，租赁合同会失效吗？", "不会仅因赠与或所有权变动而当然失效。承租人在合同占有期限内发生所有权变动的，租赁合同效力不受影响。", ["赠与", "所有权变动", "合同效力"], "high", basis(("civil_code_2020", "第七百二十五条"))),
    ("qa_written_lease_not_essential", "没签书面住房租赁合同，就完全无法维权吗？", "不是。六个月以上租赁应采用书面形式，未采用且期限无法确定的视为不定期；但付款记录、聊天记录、交房记录和实际居住事实仍可用于证明租赁关系。", ["书面形式", "证据", "不定期租赁"], "high", basis(("civil_code_2020", "第七百零七条"))),
    ("qa_landlord_delivery_duty", "房东交房后空调坏了不修，是否违反出租义务？", "出租人应在租赁期限内保持租赁物符合约定用途。空调是否属于出租人维修范围，需结合房屋设施清单、损坏原因和合同约定；自然老化通常应由出租人处理。", ["交付", "适租义务", "维修"], "high", basis(("civil_code_2020", "第七百零八条"), ("civil_code_2020", "第七百一十二条"))),
    ("qa_contract_terms_required", "住房租赁合同一般至少要写清哪些核心事项？", "至少应覆盖房屋信息、租赁用途、租期、租金及支付方式、押金、维修、费用承担、安全状况、违约责任和争议解决。2025年《住房租赁条例》还要求实名签约并明确押金扣减情形。", ["合同必备条款", "实名签约", "押金"], "medium", basis(("civil_code_2020", "第七百零四条"), ("housing_rental_regulation_2025", "第八条"), ("housing_rental_regulation_2025", "第十条"))),
    ("qa_enterprise_registration", "自称住房租赁公司的机构，经营范围没写“住房租赁”有什么风险？", "住房租赁企业应当依法登记并使用“住房租赁”表述，领取营业执照后按规定报送开业信息。经营范围明显不符时，应核查其经营主体、备案和资金监管状态。", ["二房东", "住房租赁企业", "主体核验"], "high", basis(("housing_rental_regulation_2025", "第十五条"), ("housing_rental_regulation_2025", "第十八条"))),
    ("qa_enterprise_fund_account", "住房租赁企业要求把年租金打给个人微信，可以吗？", "应高度警惕。从事转租经营的住房租赁企业应按规定设立住房租赁资金监管账户并向社会公示，通过该账户办理资金收付。转入个人账户会削弱资金安全和追溯能力。", ["租金监管", "企业收款", "资金安全"], "high", basis(("housing_rental_regulation_2025", "第十九条"))),
    ("qa_natural_person_scale", "个人收几套二房东房源，达到一定规模也要按企业规则管理吗？", "可能。自然人转租住房开展经营业务，经营规模达到国务院住房城乡建设主管部门会同有关部门规定标准的，适用住房租赁企业相关规定。", ["二房东", "自然人转租", "经营规模"], "high", basis(("housing_rental_regulation_2025", "第二十条"))),
    ("qa_broker_verify_property", "中介只发几张精修图就催签约，合法吗？", "中介发布房源前应核对委托人身份和住房权属信息、实地查看房源，并形成住房状况说明书。仅凭精修图不足以完成法定的核验义务。", ["中介", "房源核验", "虚假房源"], "high", basis(("housing_rental_regulation_2025", "第二十三条"))),
    ("qa_broker_extra_fees", "中介在标明佣金后临时加收服务费，可以拒绝吗？", "可以要求其说明收费依据。住房租赁经纪机构应明码标价，不得在标价之外加价或收取未标明费用。消费者可在签约前要求完整费用清单。", ["中介费", "明码标价", "额外收费"], "high", basis(("housing_rental_regulation_2025", "第二十六条"))),
    ("qa_platform_identity", "租房平台上的房源发布者身份不明，平台有核验义务吗？", "有。提供住房租赁信息发布服务的网络平台经营者，应核验信息发布者的真实身份信息；发现虚假或违法信息，应采取删除等必要措施。", ["平台", "实名核验", "虚假房源"], "high", basis(("housing_rental_regulation_2025", "第三十六条"))),
    ("qa_beijing_enterprise_deposit_cap", "北京住房租赁企业可以收几个月押金？", "北京条例规定，企业向承租人收取的押金一般不得超过一个月租金，并按规定通过第三方专用账户托管；单次收取租金一般不得超过三个月，超收部分应纳入监管。", ["北京", "押金上限", "资金监管"], "high", basis(("beijing_housing_rental_regulation_2022", "第三十六条"))),
    ("qa_beijing_deposit_return", "北京住房租赁企业退租后应在几天内退押金？", "合同期满或解除后，除可抵扣的租金、违约金和其他费用外，企业应自承租人返还住房后三个工作日内退还剩余押金和租金。", ["北京", "押金返还", "企业义务"], "high", basis(("beijing_housing_rental_regulation_2022", "第三十六条"))),
    ("qa_beijing_enterprise_listing_disclosure", "北京住房租赁企业网上发布房源要披露什么？", "房源信息应真实准确，并注明企业信息和发布人员信息；推荐房源时应提供房屋状况说明书，线上签约还要按规定自动提交备案。", ["北京", "房源信息", "企业披露"], "medium", basis(("beijing_housing_rental_regulation_2022", "第三十三条"), ("beijing_housing_rental_regulation_2022", "第三十四条"), ("beijing_housing_rental_regulation_2022", "第三十五条"))),
    ("qa_shanghai_fund_supervision", "上海住房租赁企业一次性收一年租金，超三个月部分怎么处理？", "上海规定企业承租个人住房从事转租业务的，应开立住房租赁交易资金监管专用账户并公示；一次性收取超过三个月租金的部分，以及超过一个月租金的押金，应存入监管账户。", ["上海", "租金监管", "押金监管"], "high", basis(("shanghai_housing_rental_regulation_2025", "第三十条"))),
    ("qa_shanghai_broker_prohibited", "上海中介可以隐瞒房屋真实交易信息赚差价吗？", "不可以。房地产经纪机构不得隐瞒真实房屋交易信息赚取租金差价，也不得为禁止出租、转租的住房提供经纪服务。", ["上海", "中介", "隐瞒信息"], "high", basis(("shanghai_housing_rental_regulation_2025", "第三十一条"))),
    ("qa_wuhan_deposit_deduction", "武汉住房租赁企业可以无故拖延返还押金吗？", "不可以。武汉明确禁止住房租赁企业及从业人员无故克扣或延迟返还押金、预收租金；企业通过转租经营的，还应将超限租金和押金纳入监管账户。", ["武汉", "押金", "企业义务"], "high", basis(("wuhan_housing_rental_regulation_2024", "第二十二条"), ("wuhan_housing_rental_regulation_2024", "第二十三条"))),
    ("qa_wuhan_platform_funds", "武汉的租房平台可以直接代收租客押金吗？", "武汉规定互联网信息服务平台经营者不得代收代付租金、押金。签约付款前应核对收款主体和平台角色。", ["武汉", "平台", "押金代收"], "high", basis(("wuhan_housing_rental_regulation_2024", "第三十三条"))),
    ("qa_zhengzhou_high_risk_rent", "郑州住房租赁企业“高收低租、长收短付”会受监管吗？", "会。住房租赁企业向房东支付的租金高于向承租人收取的租金，或向承租人收取租金的周期长于向房东支付租金的周期，属于高风险经营行为，主管部门应加强监测和警示。", ["郑州", "高收低租", "长收短付"], "high", basis(("zhengzhou_housing_rental_regulation_2026", "第三十三条"))),
    ("qa_zhengzhou_fund_account", "郑州住房租赁企业收取大额年租，必须走监管账户吗？", "从事转租业务的住房租赁企业应按规定设立住房租赁交易资金监管专用账户、向社会公示，并通过监管账户收付租金和押金。", ["郑州", "资金监管", "转租企业"], "high", basis(("zhengzhou_housing_rental_regulation_2026", "第二十四条"))),
    ("qa_guiyang_filing_deadline", "贵阳住房租赁备案通常多久办结？", "出租人应在合同订立后三十日内办理备案；提交材料符合规定的，主管部门应自收齐材料之日起三个工作日内完成租赁登记备案。", ["贵阳", "租赁备案", "办理时限"], "medium", basis(("guiyang_housing_rental_regulation_2026", "第十二条"), ("guiyang_housing_rental_regulation_2026", "第十三条"))),
    ("qa_shenzhen_safety_clause", "深圳住房租赁合同可以自行降低房屋安全责任吗？", "深圳市人大关于房屋租赁安全责任的决定要求使用示范文本，对合同条款作出改变的应特别标注，且不得改变涉及房屋安全责任的条款。", ["深圳", "安全责任", "示范合同"], "high", basis(("shenzhen_housing_rental_safety_decision_2019", "第五条"))),
    ("qa_shenyang_filing_deadline", "沈阳租房合同签订后多少天内要备案？", "沈阳要求当事人一般自房屋租赁合同签订之日起30日内办理登记备案；转租还应提供原出租人书面同意材料。", ["沈阳", "租赁备案", "转租"], "medium", basis(("shenyang_housing_rental_regulation_2007", "第九条"))),
    ("qa_xian_sublease_terms", "西安转租合同一定要书面，并且不能超过原合同期限吗？", "西安规定承租人应征得出租人书面同意后才可转租，转租合同终止日期原则上不得超过原租赁合同终止日期。", ["西安", "转租", "书面同意"], "high", basis(("xian_housing_rental_regulation_2017", "第三十一条"), ("xian_housing_rental_regulation_2017", "第三十二条"))),
    ("qa_nanchang_filing", "南昌房屋租赁合同需要登记备案吗？", "南昌实行房屋租赁登记备案制度，当事人一般应在合同签订后三十日内提交材料办理。未备案与合同效力并非同一问题，但可能产生行政管理和公共服务材料风险。", ["南昌", "备案", "合同效力"], "medium", basis(("nanchang_housing_rental_regulation_2024", "第四条"), ("nanchang_housing_rental_regulation_2024", "第八条"))),
    ("qa_guangzhou_filing", "广州住房租赁合同应如何做登记备案？", "广州要求当事人订立书面租赁合同，并一般在合同订立之日起三十日内通过房屋租赁信息服务平台或到规定机构办理登记备案。", ["广州", "备案", "书面合同"], "medium", basis(("guangzhou_housing_rental_rules_2020", "第十三条"))),
]


CONFLICT_ROWS = [
    ("conflict_one_day_lockout", "承租人迟交租金1日，出租人可直接换锁并清空物品。", ["欠租", "换锁", "强制腾退"], "self_help_eviction", "欠租应催告；解除后也应留出合理腾退时间，不得非法强制腾退。", "clause_invalid_or_unenforceable", "high", basis(("civil_code_2020", "第七百二十二条"), ("housing_rental_regulation_2025", "第十二条")), "约定书面催告宽限期和依法解除、腾退程序，明确不得断水断电、换锁或清物。"),
    ("conflict_deposit_six_months", "承租人须支付六个月租金作为押金，且任何情况下不退。", ["押金", "高额押金", "格式条款"], "unfair_forfeiture", "押金扣减应以约定情形和实际损失为基础，大额且一律不退可能构成不合理加重承租人责任。", "high_risk_but_contextual", "high", basis(("housing_rental_regulation_2025", "第十条"), ("civil_code_2020", "第四百九十七条")), "押金不超过合理范围，逐项列明扣减情形、金额、证据和返还期限。"),
    ("conflict_cleaning_fee_fixed", "退租时无论清洁状况如何均扣除2000元深度保洁费。", ["押金", "保洁费", "固定扣款"], "unfair_fixed_deduction", "固定扣款不等同于真实损失；如未明确标准、未实际发生或明显高于市场价格，容易产生争议。", "high_risk_but_contextual", "medium", basis(("housing_rental_regulation_2025", "第十条")), "约定退租清洁标准和仅在未达到交还状态时按票据合理扣除。"),
    ("conflict_twelve_month_rent", "住房租赁企业要求承租人一次性预付12个月租金且不进入监管账户。", ["长租", "预付租金", "资金监管"], "enterprise_fund_regulation", "转租经营企业收取超限租金、押金应纳入监管；直接收进个人账户会放大资金挪用风险。", "administrative_violation", "high", basis(("housing_rental_regulation_2025", "第十九条"), ("shanghai_housing_rental_regulation_2025", "第三十条")), "按合同周期收款；超过监管阈值的部分进入公示的监管账户并保留凭证。"),
    ("conflict_landlord_private_entry", "出租人可随时用保留钥匙进入房屋检查，无需通知。", ["隐私", "擅自进入", "房屋检查"], "privacy_and_quiet_enjoyment", "出租人不得擅自进入租赁住房，经同意或依法可进入的除外。", "clause_invalid_or_unenforceable", "high", basis(("housing_rental_regulation_2025", "第九条"), ("civil_code_2020", "第七百零八条")), "约定提前通知、 consented time、紧急情况例外和不得影响正常居住。"),
    ("conflict_electric_explosion_shift", "因房屋原有电路老化发生火灾，全部人身财产损失由承租人承担。", ["火灾", "电气线路", "免责"], "invalid_exemption", "造成人身损害的免责条款无效，故意或重大过失造成财产损失的免责也无效。", "clause_invalid", "high", basis(("civil_code_2020", "第五百零六条"), ("housing_rental_regulation_2025", "第七条")), "按过错和因果关系分担责任；出租人保证基础线路和房屋安全。"),
    ("conflict_gas_line_tenant", "出租房屋的燃气主管线和固定设施自然老化，全部维修费用由承租人承担。", ["燃气", "维修", "自然老化"], "risk_allocation_imbalance", "出租人原则上承担维修义务；涉及安全设施自然老化时，概括转嫁风险明显偏高。", "high_risk_contextual_unfairness", "high", basis(("civil_code_2020", "第七百一十二条"), ("civil_code_2020", "第七百一十三条"), ("housing_rental_regulation_2025", "第七条")), "区分自然老化与承租人过错，明确安全设施维修责任和紧急处置流程。"),
    ("conflict_everything_tenant_repair", "除主体结构外，所有房屋设施损坏均由承租人维修。", ["维修", "设施", "概括责任"], "risk_allocation_imbalance", "需区分自然损耗、正常使用损耗和承租人过错；概括转移会造成责任失衡。", "high_risk_contextual_unfairness", "high", basis(("civil_code_2020", "第七百一十条"), ("civil_code_2020", "第七百一十二条"), ("civil_code_2020", "第七百一十三条")), "列明设施清单、折旧和自然老化责任，并保留报修和维修记录。"),
    ("conflict_no_repair_rent_withholding", "房屋漏雨未修，承租人可拒绝支付全部租金且无需催告。", ["维修", "拒付租金", "减租"], "remedy_scope_conflict", "维修影响使用可请求减租或延长租期，但全额拒付应结合影响程度、催告和证据，不能一概而论。", "high_risk_but_contextual", "medium", basis(("civil_code_2020", "第七百一十三条")), "先书面报修催告，按不能使用范围计算减租，并保留维修和沟通证据。"),
    ("conflict_sublease_unlimited", "承租人可无限次转租，无需出租人同意。", ["转租", "无限转租", "擅自转租"], "statutory_rule_contradiction", "承租人转租应取得出租人同意；未经同意出租人可解除合同。", "clause_invalid_or_unenforceable", "high", basis(("civil_code_2020", "第七百一十六条")), "明确转租需事先书面同意，并约定次承租人责任和转租期限上限。"),
    ("conflict_sublease_beyond_term", "转租期限可超过主合同剩余租期，出租人仍受其约束。", ["转租", "超期", "二房东"], "third_party_effect_conflict", "超过主合同剩余期限的转租约定原则上对出租人不具有法律约束力。", "clause_partially_unenforceable", "high", basis(("civil_code_2020", "第七百一十七条")), "转租期限不得超过主合同剩余租期，并让次承租人核验主合同。"),
    ("conflict_auction_no_notice", "出租人拍卖房屋无需通知承租人，承租人也没有优先购买权。", ["拍卖", "优先购买权", "通知"], "statutory_right_waiver", "出租人应在拍卖五日前通知承租人；未参加拍卖仅在法定条件下视为放弃。", "clause_invalid_or_unenforceable", "high", basis(("civil_code_2020", "第七百二十七条"), ("civil_code_2020", "第七百二十八条")), "约定拍卖前通知期限、送达方式和优先购买权行使程序。"),
    ("conflict_sale_eviction", "房屋出售后新房东可要求承租人在7日内无条件搬离。", ["房屋出售", "所有权变动", "强制腾退"], "statutory_rule_contradiction", "承租人按合同占有期间发生所有权变动，不影响租赁合同效力。", "clause_invalid_or_unenforceable", "high", basis(("civil_code_2020", "第七百二十五条")), "约定买卖不破租赁及通知、交接和租金支付对象变更规则。"),
    ("conflict_priority_lease_denied", "合同期满出租人出租房屋，原承租人不享有任何优先承租权。", ["续租", "优先承租", "合同期满"], "statutory_right_waiver", "合同期满房屋承租人享有同等条件下的优先承租权。", "clause_invalid_or_unenforceable", "medium", basis(("civil_code_2020", "第七百三十四条")), "约定届满前通知、同等条件和续租协商程序。"),
    ("conflict_normal_wear_deposit", "退租时只要墙面有使用痕迹，就从押金扣除全部重新粉刷费。", ["押金", "正常损耗", "粉刷"], "normal_wear_conflict", "合理使用造成的损耗不承担赔偿责任，押金扣减应限于约定情形和可证明损失。", "high_risk_but_contextual", "high", basis(("civil_code_2020", "第七百一十条"), ("housing_rental_regulation_2025", "第十条")), "明确正常损耗标准、交房照片和实际维修票据。"),
    ("conflict_nonresidential_rental", "出租人将车库、过道和阳台分别作为卧室出租。", ["非居住空间", "隔断房", "行政违法"], "mandatory_administrative_rule", "厨房、卫生间、阳台、过道、地下储藏室、车库等不得单独出租用于居住。", "administrative_violation", "high", basis(("housing_rental_regulation_2025", "第七条"), ("housing_rental_regulation_2025", "第三十九条")), "删除非居住空间出租安排，并核验地方最小出租单位、人数和面积标准。"),
    ("conflict_overcrowding", "每间房可住任意人数，人均面积为1平方米。", ["群租", "人数上限", "人均面积"], "mandatory_administrative_rule", "单间人数上限和人均最低租住面积应符合设区市级以上地方标准。", "administrative_violation", "high", basis(("housing_rental_regulation_2025", "第七条")), "按当地标准设置人数、面积上限并在合同中写明。"),
    ("conflict_withhold_ownership_proof", "出租人可拒绝出示身份证明和房屋权属材料，承租人不得核实。", ["二房东", "权属核验", "身份证明"], "statutory_duty_conflict", "出租人应出示身份和合法出租权利材料，并配合承租人核实。", "clause_invalid_or_unenforceable", "high", basis(("housing_rental_regulation_2025", "第九条")), "约定交验身份、权属和授权材料，并保留复印件或核验记录。"),
    ("conflict_false_listing_no_liability", "平台对明显虚假房源不承担责任，也不核验发布者身份。", ["平台", "虚假房源", "核验责任"], "platform_duty_conflict", "平台经营者应核验发布者身份并处置已知虚假信息，不能以免责声明排除法定责任。", "clause_invalid_or_unenforceable", "high", basis(("housing_rental_regulation_2025", "第三十六条")), "建立实名核验、房源核验、投诉处置和下架留痕机制。"),
    ("conflict_rent_model_high_in_low_out", "企业以高于市场租金收房、低于市场租金出租，并收取全年租金。", ["住房租赁企业", "高收低租", "长收短付"], "enterprise_solvency_risk", "该模式属于高风险经营行为，容易形成资金链断裂；资金应进入监管并接受监测。", "high_risk_but_contextual", "high", basis(("housing_rental_regulation_2025", "第十九条"), ("zhengzhou_housing_rental_regulation_2026", "第三十三条")), "选择资金监管、短周期支付和经营稳健的租赁企业，并核查其备案和风险信息。"),
    ("conflict_agent_hidden_fee", "经纪机构在合同外收取未公示的“渠道服务费”。", ["中介费", "未明码标价", "额外收费"], "administrative_and_contract_violation", "经纪机构应明码标价，不得收取标价之外的未标明费用。", "administrative_violation", "high", basis(("housing_rental_regulation_2025", "第二十六条")), "签约前提供全量费用清单并写入合同，未列明费用不得收取。"),
    ("conflict_identity_not_checked", "出租人可将房屋租给拒绝出示身份证明的人，并认为无需登记。", ["实名租赁", "身份核验", "备案"], "statutory_duty_conflict", "租赁双方应实名签约，出租人不得将房屋出租给拒不出示身份证明的单位或个人，并应按规定报送居住信息。", "administrative_violation", "high", basis(("housing_rental_regulation_2025", "第八条"), ("housing_rental_regulation_2025", "第九条"), ("housing_rental_regulation_2025", "第三十七条")), "签约前完成实名核验，按属地要求登记并保护个人信息。"),
    ("conflict_request_extra_rent_repair", "房屋维修期间承租人必须按原租金全额支付，且不得要求延长租期。", ["维修", "减租", "延长租期"], "remedy_scope_conflict", "因维修影响使用的，应相应减少租金或延长租期。", "clause_invalid_or_unenforceable", "medium", basis(("civil_code_2020", "第七百一十三条")), "约定维修影响天数、减租计算方式和租期顺延规则。"),
    ("conflict_waive_safety_evidence", "承租人不得委托有资质机构检测甲醛，检测结果一律不作为解约依据。", ["甲醛", "检测证据", "解除权"], "statutory_right_waiver", "租赁物危及安全健康时承租人可解除，概括排除检测和解约救济风险很高。", "clause_invalid_or_unenforceable", "high", basis(("civil_code_2020", "第七百三十一条"), ("housing_rental_regulation_2025", "第七条")), "约定共同检测、异议复检、整改期限和超标时的减租或解约安排。"),
    ("conflict_contract_definition_disguise", "名为“委托管理”，无论是否出租均向房屋权利人支付固定收益。", ["名实不符", "资产管理", "租赁关系"], "contract_nature_conflict", "不能仅看合同名称，应根据固定对价、使用收益和空置风险实质判断是否构成租赁。", "high_risk_but_contextual", "high", basis(("civil_code_2020", "第七百零三条")), "在合同中明确法律关系、收益性质、空置风险和解除条件，避免名实不符。"),
]


def qa_records() -> list[dict]:
    return [
        {
            "id": row[0],
            "corpus_type": "qa",
            "question": row[1],
            "answer": row[2],
            "scenario_tags": row[3],
            "risk_level": row[4],
            "legal_basis": row[5],
            "cautions": [],
            "review_status": "ai_assisted_needs_lawyer_review",
        }
        for row in QA_ROWS
    ]


def conflict_records() -> list[dict]:
    return [
        {
            "id": row[0],
            "corpus_type": "conflict",
            "origin": "ai_assisted_constructed",
            "clause_text": row[1],
            "scenario_tags": row[2],
            "conflict_type": row[3],
            "legal_rule": row[4],
            "legal_basis": row[7],
            "expected_verdict": row[5],
            "expected_risk_level": row[6],
            "conflict_analysis": row[4],
            "suggested_rewrite": row[8],
            "review_status": "ai_assisted_needs_lawyer_review",
        }
        for row in CONFLICT_ROWS
    ]


def write_jsonl(path: Path, rows: list[dict]) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    ids = [row["id"] for row in rows]
    if len(ids) != len(set(ids)):
        raise RuntimeError(f"{path.name} 存在重复 ID")
    path.write_text(
        "\n".join(json.dumps(row, ensure_ascii=False, sort_keys=True) for row in rows)
        + "\n",
        encoding="utf-8",
    )


def main() -> None:
    qa = qa_records()
    conflicts = conflict_records()
    write_jsonl(QA_PATH, qa)
    write_jsonl(CONFLICT_PATH, conflicts)
    print(f"QA: {len(qa)} -> {QA_PATH}")
    print(f"Conflicts: {len(conflicts)} -> {CONFLICT_PATH}")


if __name__ == "__main__":
    main()
