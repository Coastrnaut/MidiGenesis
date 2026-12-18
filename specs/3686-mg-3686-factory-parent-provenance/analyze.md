# Analyze: MG-3686 (spec set backfill, 2026-12-18)

Read-only pass over spec.md, plan.md, tasks.md, contracts/provenance.md and the new research.md and data-model.md.

| ID | Category | Severity | Location | Summary | Resolution |
|---|---|---|---|---|---|
| A1 | Inconsistency | LOW | plan.md Project Structure vs tasks T001/T008 | The plan names tests/core/test_factory_provenance.cpp; the test is tests/core_standalone/factory_provenance_check.cpp (registered as core.factory_provenance) | tasks and code are right; recorded here, plan kept as written |
| A2 | Coverage | LOW | tasks T016 vs spec US2 scenario 5 | `--historical FILE` on accept reports the O title's entry; the spec says "with a historical record" without naming the flag | contract-level detail; T016 traces it to US2/AC5 |
| A3 | Inconsistency | LOW | spec FR-003 vs contracts/provenance.md | The contract adds `flags` and `operation` beyond FR-003's list | data-model.md defines both; additive, no FR change |

Coverage: FR-001 T004, T005, T017; FR-002 T006; FR-003 T002, T003, T006; FR-004 T003, T007; FR-005 T003, T007, T008;
FR-006 T010, T011, T016; FR-007 T009, T012; FR-008 T003, T013; FR-009 T015 (existing suites unchanged); FR-010
T002, T003; FR-011 T013 (synthetic only). SC-001..SC-004 by T008, T011-T013, T015. 15 of 15 covered.

Constitution: no conflict (Qt-free core, offline, thin Python wrapper, historical evidence preserved). No critical,
duplication or ambiguity finding.
