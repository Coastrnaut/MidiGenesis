# Analysis: MG-1878 (speckit-analyze, redone 2026-12-22)

Read: spec.md (FR-001..007, SC-001..003, AC-1, scenarios 1-4, edge cases), plan.md, tasks.md (T001-T008),
contracts/adherence-load.md, data-model.md, and the code and test they name.

| Item | Met by | Status |
|------|--------|--------|
| AC-1 adherence reported per number of simultaneous constraints | src/analysis/adherence/adherence_load.cpp:37-87; test `backlog.cap_0352.ac01_show_brief_adherence_constraint_load` (tests/core_standalone/adherence_load_check.cpp:91) | met |
| FR-001 load = given fields of plan_vs_brief, else score_vs_plan | adherence_load.cpp:48-56; test :95 (both parts present, brief part read), :109-114 (score_vs_plan only) | met |
| FR-002 one row per load ascending; songs, given, passed, all passed, rate 6 decimals, unknown at 0 | adherence_load.cpp:20-33, 71-76 (std::map order); test :91 rows, :105-107 load 0 null | met; 6-decimal rounding was untested (gap G2, fixed) |
| FR-003 totals and the part per song | adherence_load.cpp:64-69, 80-81; test :92-95 | met |
| FR-004 skip non-instrument inputs, list positions | adherence_load.cpp:44-47; test :86, :96 | met |
| FR-005 descriptive note | adherence_load.cpp:83-85; test :97-98 | met |
| FR-006 reads only, writes nothing, contacts nothing | adherence_load.cpp (no I/O, pure function of its argument) | met |
| FR-007 real compiled plans vs authored briefs; planted count-ignoring report caught | test :67-81 (instrumentPlanFromMgl + adherenceInstrumentJson), :120-128 | met |
| SC-001 loads 1, 2, 3: exactly 3 rows, hand-counted | test :91-93 | met |
| SC-002 planted single-row report detected | test :120-128 | met |
| SC-003 byte-identical second run | test :99 | met |
| Edge: given field with unknown verdict is given, not passed | adherence_load.cpp:52-54 | was untested (gap G1, fixed) |
| Edge: no reports | test :116-118 | met |
| Scenario 2 same load shares a row (sums) | test :91 (load 2 row, 2 songs, given 4) | met |
| Scenario 4 no given field: load 0, rate unknown, never met | test :101-107 | met |

Findings

| ID | Category | Severity | Location | Summary | Action |
|----|----------|----------|----------|---------|--------|
| G1 | Coverage | MEDIUM | spec.md Edge Cases; adherence_load.cpp:54 | "given but pass not stated" had no test | add a case (report with a null pass) |
| G2 | Coverage | LOW | FR-002 | 6-decimal rounding checked only on 0.5/0.75 | the G1 case gives 1 of 3: rate 0.333333 |
| G3 | Terminology | LOW | spec.md Edge Cases vs FR-004 | "refused by name" while FR-004 and the code list positions | wording only; the position is what is listed; no change to FR ids |

Constitution: Qt-free analysis unit, offline, read-only, honest descriptive note: no conflict. Coverage: 7 of 7 FR and
3 of 3 SC have tasks and code; 0 critical.
