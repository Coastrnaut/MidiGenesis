# Specification Analysis Report: MG-3715

Read-only pass over spec.md, plan.md and tasks.md (2026-12-18).

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| C1 | Coverage | MEDIUM | spec FR-003; tasks T021 | No task proves the term values equal `analyze --all`'s values for the same song. | In T021, compare one `target score` term value with `analyze --all` on the exported MIDI of the same fixture. |
| C2 | Coverage | LOW | spec SC-007; tasks T025 | The 10 s target has no explicit measuring step. | Print the elapsed time of one fixture check in T025's report (informational; fixtures are small). |
| I1 | Inconsistency | LOW | plan Summary ("seven v1-to-v4 guards") vs spec SC-003 (10 guards) | The plan counts the diff guards only; the spec adds three F guards. | Wording only: the seven diff guards plus the three F guards of US3. |
| U1 | Underspecification | LOW | tasks T023 | Two placements are offered for the acceptance-switch test. | Implement chooses one and records it in the task. |

**Coverage summary**

| Requirement | Tasks |
|---|---|
| FR-001 | T002, T006 |
| FR-002 | T007, T013 |
| FR-003 | T008, T009 (C1) |
| FR-004, FR-005 | T010, T011, T013 |
| FR-006 | T014, T018 |
| FR-007..FR-013 | T014, T015 |
| FR-014, FR-015 | T003, T016, T017, T018, T019 |
| FR-016 | T011, T021 |
| FR-017, FR-018 | T012, T021 |
| FR-019 | T022, T023 |
| FR-020 | T002, T003, T004 |
| SC-001..SC-005 | T013, T015, T019, T021 |
| SC-006 | T001 (mg_core, no Qt include), T025 |
| SC-007 | T025 (C2) |

**Constitution alignment**: no issue. Core in mg_core (src/analysis), Qt-free and offline; Python only as a thin caller;
rules files labelled synthetic (Principle VI); no dataset read (Lakh rule).

**Unmapped tasks**: none (T024 is documentation for the new command).

**Metrics**: 20 functional requirements, 7 success criteria, 25 tasks, coverage 100% (FR), ambiguity 0, duplication 0,
critical 0.

**Next actions**: no critical issue; proceed to implement, folding C1 and C2 into T021 and T025.
