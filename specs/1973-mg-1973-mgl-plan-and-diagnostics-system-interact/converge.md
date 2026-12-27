# Outside converge: MG-1973
Date: 2026-12-24. Commit: fc642405e1. Batch: batch-03 (outside reader, decision 446, dialogue A, A3; group-brief 5b).
Outcome: converged
Skill result: converged

Note: tasks.md boxes T001..T013 are all `[ ]`, but the code, fixtures (tests/fixtures/mgl/mg1973/) and tests exist on
fc642405e1 and passed in gate 2; boxes were not ticked (outside reader).

Entry chain ("TR"): `midigenesis mgl transitions PLAN|FOLDER... [--json] [--out FILE]` — src/cli/main.cpp:3718
runMglCommand → src/cli/mgl_cli.cpp:1417 → :1450-1453 → cmdTransitions :985-1034 → src/mgl/transition_report.cpp
(transitionEntry, detection :18-33, text :81-100, JSON :138).

| Req | Entry point and caller chain (file:line) | Reached | Gate test (labels) | Gate result | User-visible promise | Promise tested by | Gap |
|-----|------|-----|-----|-----|-----|-----|-----|
| FR-001 | TR mgl_cli.cpp:1018-1028 → transitionEntry | yes | mgl.transition_report (tier_gate) case detect; cli.mgl_transitions_set (tier_gate) | Passed; Passed | per-song change lines; usage line mgl_cli.cpp:115 | cli.mgl_transitions_set (regex) | — |
| FR-002 | transition_report.cpp:18 (category "transition"), :27-33 (override engine unless muted, else track engine) | yes | mgl.transition_report (detect, muted) | Passed | — | — | — |
| FR-003 | transition_report.cpp:87 "... (information)" | yes | mgl.transition_report (none); cli.mgl_transitions_set | Passed | "none_a.mgl: no transition at any of its 2 section changes (information)" | both tests | — |
| FR-004 | TR returns 0 after report :1033; usage exits :987, :1002, :1007, :1016 | yes | cli.mgl_transitions_set (exit 0), cli.mgl_transitions_out_refused (exit 2); mgl.transition_report (invalid → not checked) | Passed | "error: --out names the input file '...'; transitions never writes over a plan it reads" | cli.mgl_transitions_out_refused (regex) | — |
| FR-005 | TR --json :1030 → transitionReportJson schema mg.transition_report/1, summary | yes | cli.mgl_transitions_json; mgl.transition_report (json) | Passed | summary "songs 3, with a transition 1, without 2, not checked 0" | cli.mgl_transitions_set | — |
| FR-006 | report text has no quality wording | yes | mgl.transition_report (no "better"/"quality") | Passed | — | mgl.transition_report | — |
| FR-007 | TR writes only stdout or --out :1031; tests read only mg1973 fixtures | yes | mgl.transition_report readonly (SHA-256 before/after); cli.mgl_transitions_out_refused | Passed | — | — | — |
| FR-009 | TR folder walk :994-1005 (recursive *.mgl/*.json, sorted generic path) | yes | cli.mgl_transitions_set (folder input); mgl.transition_report (1,000 plans < 60 s, in memory) | Passed | — | — | — |
| FR-008 | no planner change in this id (split proposed) | n/a (process: scope statement) | — | — | — | — | — |
| SC-001 | as FR-003 on set/ | yes | cli.mgl_transitions_set | Passed | — | — | — |
| SC-002 | as FR-002 muted | yes | mgl.transition_report (muted) | Passed | — | — | — |
| SC-003 | as FR-007 | yes | mgl.transition_report (readonly hashes) | Passed | — | — | — |

## Gaps
None.
