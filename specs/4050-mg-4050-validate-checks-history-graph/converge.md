# Outside converge: MG-4050 (validate, health and the write guard report damage in the history graph)

Date: 2026-12-24. Commit: fc642405e1. Batch: batch-04 (outside converge, decision 446 A3, 5b).
Outcome: gaps (2, both LOW: no FR is unbuilt; one proof is a survey log, one edge-case wording differs).

Entry points: `midigenesis_ws` (dispatch src/cli_ws/ws_cli.cpp:2789 validate, :2795 command, :2799 health) and the
`midigenesis_ws studio ...` host (src/cli_ws/studio_host.cpp:731 `h.openProject = openStudioProject`).
Shared check: `ws::historyProblems` src/workspace/damage_context.cpp:144 (verifyGraph(true), remark list left out).
Write guard: `guardRecheck` ws_cli.cpp:1100 -> `recheckBeforeWrite` src/workspace_qt/write_check.cpp:36 -> `writeCheckFacts`
:12 (integrity + history, :18-20) -> `recheckWithFacts` :27 (first problem, count, ways out).
Tests (tests/cli/CMakeLists.txt:2204-2216, tests/cli/ws_provider/test_mg4050_history_damage.cpp), all labels tier_gate, all Passed in gate 2:
backlog.mg_4050.ac01_validate_and_health_name_history, backlog.mg_4050.ac02_guard_refuses_history_damage,
backlog.mg_4050.fr003_studio_command, backlog.mg_4050.fr002_health_history_unreadable.

| Item | Caller from entry point | Gate test | User-facing text | Gap |
|---|---|---|---|---|
| FR-001 validate runs the check, exit 5 | ws_cli.cpp:2789 -> cmdValidate :541 -> :628-629 historyProblems -> damage_context.cpp:144 | ac01_validate_and_health_name_history (tier_gate) Passed | `problem: history: ws.graph.commit_record rev_...`; checked (test :125) | none |
| FR-002 health lists it, integrity problems, can save no, exit 5 | ws_cli.cpp:2799 -> cmdHealth :1129 -> :1159 (unreadable) / :1163 historyProblems | ac01_... Passed; fr002_health_history_unreadable Passed | `integrity  problems`, `can save   no`, `history: ws.store.corrupt: the history cannot be read`; checked (test :149, :160-163) | none |
| FR-003 every writing command's guard runs it before a write; studio host too | ws_cli.cpp:2795 cmdCommand -> guardRecheck at :1452 (also :1501, :1589, :1946, :2449, :2582, :2699) -> write_check.cpp:36; studio: studio_host.cpp:731 -> openStudioProject :113 -> recheckForStudioWrite :180 -> ws_cli.cpp:2726 | ac02_guard_refuses_history_damage Passed; fr003_studio_command Passed | `ws.health.corrupt ...` | none |
| FR-004 refusal names first problem, count, ways out | write_check.cpp:27-34 | ac02_... Passed; fr003_studio_command Passed | `1 problem(s) in all`, `opens read-only`, `export an intact version`, `restore a backup into a new folder`; checked (test :177-178, :215) | none |
| FR-005 survey findings on healthy songs not reported | damage_context.cpp:152 historyRemarkCodes | ac01_... clean-song half Passed; the 29-song survey is a log (research.md R1, spec6-logs/history-damage/survey4050-r2.out), not a registered test | none | survey not a gate test |
| FR-006 read-only commands not blocked | ws_cli.cpp info/history/export paths take no guard | ac02_... (info, history, export --revision, export --out) Passed | none | none |
| FR-007 clean songs unchanged | as FR-001/002 (no line when no finding) | ac01_... clean song Passed; the other midigenesis_ws tests Passed with the guard in place | none | none |
| FR-008 no write, repair or delete | historyProblems and writeCheckFacts only read | ac02_... and fr003_... database bytes identical, Passed | none | none |
| SC-001 2/2 report, 1/1 refused | as FR-001..003 | ac01_..., ac02_... Passed | as above | none |
| SC-002 0 surveyed songs refused | as FR-005 | survey log only | none | survey not a gate test |
| SC-003 database byte-identical | as FR-008 | ac02_..., fr003_... Passed | none | none |
| SC-004 each AC has a command-line test that fails without the call | the four tests above | Passed; planted faults are patches in MidiGenesis-tmp/spec-handover (not re-run here) | none | none |
| Edge: history unreadable, validate | ws_cli.cpp:603-605 pushes `CODE: message` without the `history:` prefix and the words "the history cannot be read" | no test for validate (fr002 covers health only) | `CODE: message` | wording differs from the edge case, untested |

Gaps
1. FR-005/SC-002: the no-false-refusal survey over every song fixture is a recorded log, not a registered gate test (LOW).
2. Edge case "history cannot be read": validate reports it as a problem (exit 5) but not in the `history: CODE: the history
   cannot be read ...` form, and no gate test covers validate on an unreadable history (LOW).
Note: T012 and T013 are open boxes although the health part of T012 is built and its test passed; not ticked here.
