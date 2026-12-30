from backend.routing import (
	adaptive_plan,
	plan,
	predicted_roles,
	predicted_route,
	route_for,
	rowen_plan,
)


def test_generic_concept_is_direct():
	route = plan("什么是状态机？",5)
	assert route.mode == "direct"
	assert route.required_roles == ()


def test_project_question_is_single_hop_with_roles():
	route = plan("本固件中 filterCal_mainloop如何实现滤芯复位？",5)
	assert route.mode == "single_hop"
	assert route.required_roles


def test_adaptive_plan_distinguishes_three_routes():
	assert adaptive_plan("什么是看门狗？",5).mode == "direct"
	assert adaptive_plan("main.c中哪些任务按10ms执行？",5).mode == "single_hop"
	assert adaptive_plan("先查需求定义，再定位启动冲洗的代码实现",5).mode == "multi_hop"


def test_rowen_trigger_never_reports_three_way_label():
	route = rowen_plan("main.c中哪些任务按10ms执行？",5)
	assert predicted_route("rowen_trigger", route) is None
	assert predicted_roles("rowen_trigger", route) is None


def test_fixed_single_round_is_always_single_hop():
	route = route_for("fixed_single_round", "什么是状态机？",5)
	assert route.mode == "single_hop"
	assert predicted_route("fixed_single_round", route) == "single_hop"
	assert predicted_roles("fixed_single_round", route) is None


def test_heuristic_roles_are_exposed():
	route = route_for("heuristic_routed", "本固件中 filterCal_mainloop如何实现？",5)
	assert predicted_roles("heuristic_routed", route) is not None
	assert predicted_route("heuristic_routed", route) == route.mode
