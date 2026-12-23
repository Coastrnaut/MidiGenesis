# Specification Analysis: MG-1338 (speckit-analyze, 2026-12-22)

Artifacts: spec.md, plan.md, tasks.md (T001-T018), research.md, data-model.md, contracts/spend-views.md, constitution
3.1.0.

| ID | Category | Severity | Location | Summary | Fix |
|----|----------|----------|----------|---------|-----|
| F1 | Inconsistency | LOW | spec.md FR-012/FR-013, Traceability | FR-013 listed before FR-012; Traceability's shared rules stopped at FR-012 | fixed: order restored, Traceability FR-009..FR-013 |
| F2 | Inconsistency | MEDIUM | spec.md FR-005 vs research R3, tasks T008, contract | spec said `awaiting_result` = "no settle line" and `journal_missing` = unreadable only; tasks and contract give `journal_missing` also for a readable journal without the request | fixed: FR-005 now: request present without final settle → `awaiting_result`; final settle → `journal_settled`; unreadable or no line → `journal_missing` |
| F3 | Ambiguity | LOW | spec.md SC-002 | "5 of 5" counts the AC-2 plant, which is in the proposed split | fixed: "4 of 4 in part 1, the fifth with the split" |
| C1 | Coverage | MEDIUM | tasks T009, contract | contract's ring text line not in any task | fixed: T009 names the line (attributed, unattributed or overattributed) |
| C2 | Coverage | MEDIUM | FR-011 (never writes files) | no task asserted the read-only rule | fixed: T010 compares SHA-256 of spend file, journal and ring ledger before and after; also asserts `journal_missing` |
| A1 | Ambiguity | LOW | FR-006 "cloud provider through the ring" vs T009 provider `claude` | research R4 explains the ring route is the shares' only cloud route | kept: T009's provider label is the testable form |

## Coverage

| Requirement | Tasks |
|-------------|-------|
| FR-001 | T002, T003 |
| FR-002, FR-003 | T004-T007 |
| FR-004, FR-005 | T008-T010 |
| FR-006 | T009, T010 |
| FR-007, FR-008 | T012-T015 (split) |
| FR-009 | T008 (worstMicrosOf), T012 (MG-1376 figures) |
| FR-010 | T017 |
| FR-011 | T009, T010 |
| FR-012 | T010 (no `utc`), T012 (no `ended_at`) |
| FR-013 | T005, T009, T012 |
| SC-001..SC-004 | T006, T010, T014, T002-T003, T018 |

Unmapped tasks: none (T001, T016, T018 are setup and polish).

## Constitution

No conflict: Qt-free workspace helper (II), nothing sends (III), planted answer keys (V), unknown costs stay bounds (VI),
no secrets or paths in output (VII).

## Metrics

Requirements 13 FR + 4 SC; tasks 18; coverage 100%; ambiguities 2 (1 fixed, 1 kept); duplications 0; critical 0; high 0.

## Next actions

Ready for implement for part 1 (T001-T011, T016-T018) once MG-1336 is on main for US3; the AC-2 split (T012-T015)
needs its own id and MG-1376 on main.
