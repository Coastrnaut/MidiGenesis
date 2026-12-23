# Analysis: MG-1336 (speckit-analyze, 2026-12-22)

Artifacts: spec.md, plan.md, tasks.md, data-model.md, contracts/spend-reconcile.md. Constitution 3.1.0.

| ID | Category | Severity | Location | Summary | Fix applied |
|----|----------|----------|----------|---------|-------------|
| C1 | Coverage | MEDIUM | spec FR-012, tasks | No task wrote the input hashes, tariff date and policy hash | T016 now names them |
| C2 | Coverage | MEDIUM | spec FR-013, tasks | No test showed the report is free of paths | T023 checks that no given input path appears |
| F1 | Inconsistency | MEDIUM | data-model `kind`, spec | Blocks (MG-1150) appeared in the data model only | Edge case added to spec; T013 and data model aligned |
| L1 | Underspecification | LOW | plan Performance Goals | 5 s for 10 000 requests has no SC or test | Kept as a plan goal only; not an acceptance item |

Coverage: FR-001..FR-017 and SC-001..SC-004 each map to at least one task (FR-001/FR-015 → T022, T023; FR-002..FR-004
→ T010-T011; FR-005..FR-007, FR-017 → T013-T014; FR-006, FR-009, FR-010, FR-012 → T016-T017; FR-008 → T019-T020;
FR-011, FR-016 → T007, T022-T023; FR-013 → T023; FR-014 → T004-T005). Unmapped tasks: none (T001, T024-T027 are
process and governance).

Constitution alignment: no conflict (Qt-free, offline, read-only, honest absent values).

Metrics: 17 requirements, 4 success criteria, 27 tasks, coverage 100%, ambiguities 0, duplicates 0, critical 0.
After the fixes: 0 open findings above LOW.
- Amendment after MG-1337 planning (2026-12-22, same session, before any gate): the tariff and its fixed-point pricing moved from tools/evidence into mg_core (`include/midigenesis/ai/spend_tariff.h`, task T005a) so MG-1337's cost records share one price source.
