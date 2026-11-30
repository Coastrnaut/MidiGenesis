# Tasks: MG-007 Automation runner

**Input**: spec.md, plan.md
**Tests**: required (constitution §V). `[x]` = verified by gate evidence in `.autonomy/evidence/MG-007/`.

- [x] T001 Implement step table, raw log capture and manifest in scripts/run-gates.ps1 (FR-001..003)
- [x] T002 Fix UTF-16 log encoding and relative path bugs found by the ledger validator
- [x] T003 Implement resume skip and stale-revision refusal (FR-004, FR-005)
- [x] T004 Demonstrate interruption (fail-probe) and resume; record evidence (SC-001..003)

## Dependencies

Tests before implementation; gate run after all tasks; evidence recorded last.
