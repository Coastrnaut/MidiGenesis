# Specification Analysis Report: MG-1009

Read-only analysis of spec.md, plan.md and tasks.md against the constitution (2026-12-09).

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| A1 | Coverage | LOW | spec.md US1/AC4; tasks.md T008 | The `failed` case status (generation fails or writes no file) has no planted negative in the test mode; T006 implements it but nothing exercises it. | In T008 add one planted extra case (an unknown preset name) in a separate record and expect `failed` and exit 1; keep the five development cases unchanged. |
| A2 | Underspecification | LOW | spec.md FR-014; data-model.md | A mutation map naming the same group twice is not specified. | Treat a repeated group as an input error (exit 2), consistent with duplicate manifests (FR-006). |
| A3 | Inconsistency | LOW | spec.md FR-005; contracts/baseline-cli.md | The spec names the refusal text, the contract adds its exit code (1); no conflict, the contract is the more detailed source. | None. |
| A4 | Terminology | LOW | plan.md, quickstart.md, tasks.md | The fixture test was named two ways during planning; now one name, `governance.r8_baseline_fixture`, everywhere. | None (fixed before analyze). |

**Coverage Summary Table**

| Requirement | Has Task? | Task IDs | Notes |
|-------------|-----------|----------|-------|
| FR-001 offline twice | Yes | T006, T008 | |
| FR-002 five cases, seed 2026 | Yes | T006 | |
| FR-003 file and event hashes, independent reader | Yes | T006 | |
| FR-004 build identity | Yes | T006 | |
| FR-005 compare, refusal, mismatch | Yes | T007, T008 | |
| FR-006 manifest input rules | Yes | T002, T003 | |
| FR-007 grouping and statistics | Yes | T003, T004 | |
| FR-008 exclusions | Yes | T003, T004 | |
| FR-009 refusals, exit 1, one-sided groups | Yes | T003, T005, T013 | |
| FR-010 ratios, minimums, number format | Yes | T003, T005 | |
| FR-011 outcome mapping | Yes | T009, T010, T011 | |
| FR-012 critical counts | Yes | T009, T011 | |
| FR-013 uncatalogued defect | Yes | T009, T013 | |
| FR-014 mutation map | Yes | T009, T011 | A2 |
| FR-015 F24 deferral | Yes | T011 | |
| FR-016 TSV, deterministic, no paths | Yes | T001, T008, T013 | |
| FR-017 no product timing samples | Yes | T012 (planted only) | |
| SC-001..SC-006 | Yes | T008, T013, T015 | |

**Constitution Alignment Issues**: none (Qt-free tool, offline, C++/CMake only, no fixture or golden changes, no
fabricated measurement).

**Unmapped Tasks**: none (T001 setup, T014-T015 registration and verification).

**Metrics**: 17 functional requirements, 6 success criteria, 15 tasks, coverage 100%, ambiguities 0, duplications 0,
critical 0, high 0, medium 0, low 4.

## Next Actions

No CRITICAL or HIGH findings: proceed to `/speckit-implement`. Apply A1 and A2 during implementation (planted failed
case in T008, repeated mutation group as exit 2 in T009/T011); both stay inside existing tasks and change no FR id.
