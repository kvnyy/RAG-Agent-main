import json
from hashlib import sha256
from pathlib import Path

import pytest

CODE	=	"""#include	"board.h"

#define	FLUSH_MS30000

void	WorkScan_mainloop(void)
{
	if	(flush_timer	>=	FLUSH_MS)	{
	enter_flush();
	}
}

void	Pump_Check(void)
{
	if	(pump_duty	>80)	{
	stop_pump();
	}
}
"""

REQUIREMENT	=	"""1.启动冲洗时间为30秒。
2.待机超过24小时应触发一次冲洗。
3.水泵连续运行超过1小时应停机保护。
"""

MANUAL	=	"""#净水机说明书

##冲洗模式

手动冲洗持续18秒，启动冲洗持续30秒。
"""


def	write_snapshot(root:	Path)	->	tuple[Path,	Path]:
	code	=	_write(root,	"src/main.c",	CODE)
	req	=	_write(root,	"req/requirements.txt",	REQUIREMENT)
	doc	=	_write(root,	"docs/manual.md",	MANUAL)
	manifest	=	{
	"snapshot":	"synthetic-rq1-v1",
	"files":	[
	{"id":	"SRC1",	"path":	"src/main.c",	"role":	"code",	"format":	"c",
	"revision":	"1",	"sha256":	code},
	{"id":	"REQ1",	"path":	"req/requirements.txt",	"role":	"requirement",
	"format":	"text",	"revision":	"1",	"sha256":	req},
	{"id":	"DOC1",	"path":	"docs/manual.md",	"role":	"doc",	"format":	"markdown",
	"revision":	"1",	"sha256":	doc},
	],
	}
	manifest_path	=	root	/	"manifest.json"
	manifest_path.write_text(json.dumps(manifest,	ensure_ascii=False,	indent=2),	encoding="utf-8")
	return	root,	manifest_path


def	_write(root:	Path,	relative:	str,	content:	str)	->	str:
	path	=	root	/	relative
	path.parent.mkdir(parents=True,	exist_ok=True)
	path.write_text(content,	encoding="utf-8")
	return	sha256(path.read_bytes()).hexdigest()


def	authoring_payload()	->	dict:
	return	{
	"snapshot":	"synthetic-rq1-v1-builder",
	"sources":	[
	{"id":	"SRC1",	"path":	"src/main.c",	"role":	"code",	"format":	"c",	"revision":	"1"},
	{"id":	"REQ1",	"path":	"req/requirements.txt",	"role":	"requirement",
	"format":	"text",	"revision":	"1"},
	{"id":	"DOC1",	"path":	"docs/manual.md",	"role":	"doc",	"format":	"markdown",
	"revision":	"1"},
	],
	"questions":	[
	{
	"qid":	"Q-DIRECT",
	"project_id":	"synthetic",
	"question_type":	"concept",
	"question":	"什么是状态机？",
	"route_gold":	"direct",
	"roles":	[],
	"groups":	[],
	"hop_rationale":	"通用概念，不需要项目语料",
	"verification_status":	"human_verified",
	},
	{
	"qid":	"Q-SINGLE",
	"project_id":	"synthetic",
	"question_type":	"code_understanding",
	"question":	"main.c中启动冲洗阈值是多少？",
	"route_gold":	"single_hop",
	"roles":	["code"],
	"groups":	[[{"source_id":	"SRC1",	"unit":	"line",	"start":3,	"end":11}]],
	"hop_rationale":	"一次检索即可定位宏定义",
	"verification_status":	"human_verified",
	},
	{
	"qid":	"Q-MULTI",
	"project_id":	"synthetic",
	"question_type":	"requirement_to_code",
	"question":	"需求中的启动冲洗30秒如何对应到代码实现？",
	"route_gold":	"multi_hop",
	"roles":	["requirement",	"code"],
	"groups":	[
	[{"source_id":	"REQ1",	"unit":	"line",	"start":1,	"end":1}],
	[{"source_id":	"SRC1",	"unit":	"line",	"start":3,	"end":11}],
	],
	"hop_rationale":	"先在需求中确认30秒阈值，再据此定位代码宏定义",
	"verification_status":	"human_verified",
	},
	],
	}


@pytest.fixture
def	snapshot_dir(tmp_path:	Path)	->	tuple[Path,	Path]:
	root	=	tmp_path	/	"raw"
	root.mkdir()
	return	write_snapshot(root)


@pytest.fixture
def	authoring_file(tmp_path:	Path)	->	Path:
	path	=	tmp_path	/	"authoring.json"
	path.write_text(json.dumps(authoring_payload(),	ensure_ascii=False),	encoding="utf-8")
	return	path
