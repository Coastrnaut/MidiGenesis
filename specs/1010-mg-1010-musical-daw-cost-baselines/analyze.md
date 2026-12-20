# Specification Analysis Report: MG-1010

Artifacts: spec.md (FR-001..FR-014, SC-001..SC-005, US1..US3), plan.md, research.md, data-model.md,
contracts/musical-baseline-cli.md, tasks.md (T001..T009); constitution checked.

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| A1 | Underspecification | LOW | spec.md Edge Cases; research.md R2 | When the only tempo event is after tick 0, the tempo "in effect at tick 0" is the MIDI default. | Implement as `default (no tempo event)` at tick 0 and count the later event in tempo_changes; add a planted case in T003. |
| A2 | Coverage | LOW | spec.md FR-012; tasks T005 | Path privacy is checked only on the record, not on stdout. | Driver also scans the check's stdout for the work path (T005). |
| A3 | Inconsistency | LOW | data-model.md; spec.md FR-004 | Data model column names (`tempo_deviation_pct`) are the concrete form of the FR-004 wording. | None; keep the data-model names. |

**Coverage Summary**

| Requirement | Has task | Tasks |
|-------------|----------|-------|
| FR-001, FR-002 | yes | T001, T005 |
| FR-003, FR-013 | yes | T004 |
| FR-004, FR-005, FR-006 | yes | T003, T004 |
| FR-007 | yes | T004, T005 |
| FR-008, FR-014 | yes | T002, T005 |
| FR-009 | yes | T002, T007 |
| FR-010 | yes | T002, T008 |
| FR-011 | yes | T003, T005, T006 |
| FR-012 | yes | T003, T005 |
| SC-001..SC-005 | yes | T003, T005, T009 |

**Constitution alignment**: no issues (offline, Qt-free tooling, C++/CMake, no fabricated listening or host runs, no
spend or holdout access).

**Unmapped tasks**: none (T007/T008 map to US2/US3 via the status record).

**Metrics**: 14 FR + 5 SC; 9 tasks; coverage 100%; ambiguity 1 (A1, low); duplication 0; critical 0; high 0;
medium 0; low 3.

**Next actions**: proceed to `/speckit-implement`; fold A1 and A2 into T003/T005 (no spec change needed).

## Analysis 2026-12-20 (AC04 residual update: Clarifications 2026-12-20, plan update, data-model, contract, tasks Phase 7)

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| B1 | Ambiguity | LOW | spec.md US1/AC6 | The planted 3/4 scenario writes the note counts as `<n>`/`<m>`. | Hand-computed values go in the self-test (T013); no spec change. |
| C1 | Underspecification | LOW | tasks.md T016 | New schema literals (`mg.musical_cases/2`, `mg.musical_baseline/2`) could need an interface-index update. | Today's index lists none of the `mg.musical_*` literals (tools/ literals are not indexed); T016 runs `governance.interface_index` in check mode, which catches a need. |
| F1 | Inconsistency | LOW | plan.md Technical Context | `Storage` still names `tests/governance/r8/musical_baseline/` while the structure tree names the moved path. | Wording only; the structure note explains the move. |

**Coverage**: FR-002 (T014), FR-004 (T012), FR-008 (T014, T015), FR-011 (T013), FR-013 (T012), SC-001 (T014, T015),
SC-002 (T013), SC-004 (T014, T015), SC-005 (T015). Every Phase 7 task maps to a requirement; no unmapped task.

**Constitution**: Qt-free (mg_repo_check), offline (no provider, `generate` only), C++/CMake tooling, no fabricated
listening (modulation not simulated, `not evaluated`): no conflict.

**Metrics**: 14 FR + 5 SC; 16 tasks; coverage 100%; ambiguity 1; duplication 0; critical 0; high 0; medium 0; low 3.

**Next actions**: proceed to `/speckit-implement`.
