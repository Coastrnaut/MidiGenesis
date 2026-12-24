# Converge draft (writer): MG-2994 (group-6 build agent)

Date: 2026-12-23. Commit: the group-6 branch commit that adds this file (feat/group-6-evaluation, from integ/gate-2 50da34ec22).
Outcome (writer's draft; the outside converge after the build decides): converged by reading (no task appended; the open tasks are runs). Nothing built or run yet (no builds before the end of gate 2): every row below is met by reading only; task boxes stay open until the agent's own build and test logs exist. All tests named here carry no `history` or `full` label (gate tier).
Plants (patches outside the repository, C:/GIT/MidiGenesis-tmp/spec-handover/): planted-2994-{no-version,no-notes,reasons-dropped,family-na}.patch.

Caller chain: `midigenesis_ws studio theory check --input SONG --report --json` -> catalog row src/cli/studio/studio_theory.cpp:888 ->
cmdTheoryCheck (studio_theory.cpp:202) -> `--report` at studio_theory.cpp:381 -> theory::checkReport (src/theory/check_report.cpp:190).

| Item | Code | Registered test (tests/cli/CMakeLists.txt:1541-1551) |
|---|---|---|
| FR-001 opt-in, SC-003 unchanged without it | studio_theory.cpp:381 | backlog.mg_2994.ac01_report_named_located (plain call equals the goldens) |
| FR-002, FR-003 named, versioned, located findings; SC-001 | check_report.cpp:190 | backlog.mg_2994.ac01_report_named_located |
| FR-004 one line per selected rule | check_report.cpp (rule lines) | same test |
| SC-002 planted reports | theory_report_cli.cmake mode planted | backlog.mg_2994.ac01_planted (3 rejected) |
| FR-005, FR-006 no checker/metric change | no change in src/theory checkers or the registry | existing cli.r6_theory_check goldens |
| SC-004 under 50 ms | timed in the report mode | backlog.mg_2994.ac01_report_named_located (to run) |

```
PATH   command: midigenesis_ws studio theory check --input main-01.mgl --report --json
INPUT  the fixture song tests/fixtures/r6/main/songs/main-01.mgl
SEES   exit 0; result.report (schema mg.theory.check_report/1) with per finding rule, convention, version, notes
STORED nothing (read-only)
KILL   not applicable (nothing paid or stored)
NOT    the same call without --report: no report key, bytes as the goldens
TEST   backlog.mg_2994.ac01_report_named_located (gate tier), runs midigenesis_ws; also cli.group6_evaluation_e2e
```
