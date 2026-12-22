# Analysis: MG-1878 (speckit-analyze, redone 2026-12-22 16:15 EST at feat/r7-g051-mgl 80b8bcd46a)

Read: spec.md (FR-001..007, SC-001..003, scenarios 1-4, edge cases), plan.md, tasks.md (T001-T008),
contracts/adherence-load.md, data-model.md, constitution 3.1.0, and the code and test they name. Code:
src/analysis/adherence/adherence_load.cpp. Test: tests/core_standalone/adherence_load_check.cpp, registered as
`backlog.cap_0352.ac01_show_brief_adherence_constraint_load` (tests/adherence.cmake:81-83).

## FR/SC/AC table

| Item | Met by (file:line or test) | Task | Gap |
|------|----------------------------|------|-----|
| AC-1 adherence per number of simultaneous constraints | adherence_load.cpp:37-87; test :88-99 | T003-T005 | none |
| FR-001 load = given fields of plan_vs_brief, else score_vs_plan | adherence_load.cpp:48-56; test :95 (brief part read), :110-114 (score_vs_plan only) | T005 | none |
| FR-002 one row per load ascending; songs, given, passed, all passed, rate to 6 decimals | adherence_load.cpp:20-33, :57-63, :71-76 (std::map order); test :91, :121-122 (rate 0.333333) | T003, T005 | :121-122 added after the last run (G4) |
| FR-003 totals and the part per song | adherence_load.cpp:64-69, :80-81; test :92-95 | T005 | none |
| FR-004 skip non-instrument inputs, list their index | adherence_load.cpp:44-47, :82; test :84-86, :96 | T005 | none |
| FR-005 descriptive note | adherence_load.cpp:83-85; test :97-98 | T005 | none |
| FR-006 reads only, writes nothing, contacts nothing | adherence_load.cpp:37-87 (a pure function of its argument; no I/O, no network) | T005 | none |
| FR-007 real compiled plans vs authored briefs; planted count-ignoring report caught | test :67-83 (instrumentPlanFromMgl + adherenceInstrumentJson), :128-136 | T003, T004 | none |
| SC-001 loads 1, 2, 3: exactly 3 rows, hand-counted | test :72-77 (hand counts in comments), :91-93 | T003 | none |
| SC-002 planted single-row report detected | test :128-136 | T003 | none |
| SC-003 byte-identical second run | test :99 | T003 | none |
| Scenario 1 rows ascending with the rate | test :91, :93 | T003 | none |
| Scenario 2 same load shares a row (sums) | test :74-75, :91 (load 2: 2 songs, given 4, passed 2) | T003 | none |
| Scenario 3 no brief part: score_vs_plan, the part named per song | adherence_load.cpp:48, :66; test :110-114 | T003, T005 | none |
| Scenario 4 no given field: load 0, rate unknown, never all passed | adherence_load.cpp:21, :57; test :101-107 | T003 | none |
| Edge: no reports | test :124-126 | T003 | none |
| Edge: given field with unknown verdict is given, not passed | adherence_load.cpp:52-54; test :116-121 | T003 | :116-121 added after the last run (G4) |
| Edge: non-instrument report listed as skipped by index | adherence_load.cpp:44-47; test :96 | T005 | wording G3 |

## Findings

| ID | Category | Severity | Location | Summary | Action |
|----|----------|----------|----------|---------|--------|
| G1 | Coverage | MEDIUM | spec Edge Cases; adherence_load.cpp:54 | the unknown-verdict edge had no test | closed by test :116-121 (1419df64af) |
| G2 | Coverage | LOW | FR-002 | 6-decimal rounding was checked only on 0.5 and 0.75 | closed by test :122 (1 of 3 = 0.333333) |
| G3 | Terminology | LOW | spec Edge Cases ("refused by name") vs FR-004 and code (index) | the index is what is listed | wording only, no FR or SC id changes; no edit |
| G4 | Evidence | MEDIUM | tasks T006, evidence/run.md | T006 and the run in evidence/run.md came before the G1/G2 test lines; the test has not been rebuilt or run since | rebuild mg_core_tests and run `cap_0352\|adherence` when G051 builds again; update evidence/run.md |

Constitution: Qt-free analysis unit (src/analysis), offline, read-only, with a descriptive note and no verdict
change: no conflict. Coverage: 7 of 7 FR, 3 of 3 SC, 4 of 4 scenarios and 3 of 3 edge cases have a task and code;
0 critical, 0 high, 2 medium (G1 closed, G4 open), 2 low (G2 closed, G3 wording).
