# MG-3919 converge (2026-12-22, slot 5, reading only)

Read spec.md, plan.md, tasks.md and tests/core_standalone/template_tempo_check.cpp (cases: no argument = MG-1585,
`bridge` = MG-3919; registered backlog.cap_0211.ac02_template_keeps_tempo_ramp and
backlog.cap_0501.ac05_keep_relative_tempo_change_when_appl, both passing in run t4). src/arrange/templates.cpp unchanged
(the test found no gap). Constitution: test-only, mg_core, Qt-free, offline.

| Item | Met by | Result |
|---|---|---|
| FR-001 each tempo change of a source section at the same tick offset from the placed section's start | bridgeCase(): want list (0,100), (12*B+2*Q,84), (15*B,100) read at each tick and one tick before (template_tempo_check.cpp:128-136) | met |
| FR-002 planted `absolute-tick` fails | bridgeCase() :137-142 | met |
| FR-003 no tempo changes gives one point; source map unchanged | :144-146 flat case; :136 sameTempos(s.timeMap, before) | met |
| FR-004 MG-1585 test keeps name, checks and output | no-argument path unchanged; CMakeLists.txt:461-462 unchanged | met |
| FR-005 offline | in-process mg_core_tests | met |
| SC-001 bridge change at the same bar and beat offset (1 of 1) | bridgeCase() | met |
| SC-002 planted fault refused (1 of 1) | bridgeCase() | met |
| SC-003 one tempo point; source unchanged | bridgeCase() flat + sameTempos | met |
| US1/AC1 | as SC-001, placed bridge source label `bridge` (:126) | met |
| US1/AC2 | as SC-002 | met |
| US1/AC3 | as SC-003 | met |
| Edge: bridge placed twice | MG-1585 case `twice` (:180-187), as the spec says | met |
| Edge: placed section shorter than the change's offset | MG-1585 case `cut` (:188-191) covers a cut ramp; no bridge-specific case | met by the existing case (LOW) |
| Edge: source tempo map unchanged | :136 | met |

Outcome: converged; one LOW note. tasks.md unchanged.
