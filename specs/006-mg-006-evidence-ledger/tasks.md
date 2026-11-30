# Tasks: MG-006 Evidence ledger

**Input**: spec.md, plan.md
**Tests**: required (constitution §V). `[x]` = verified by gate evidence in `.autonomy/evidence/MG-006/`.

- [x] T001 Write validator tests for each rejection rule in tests/scripts/test_ledger.py (FR-003..006)
- [x] T002 Implement scripts/ledger.py init/validate/record/set/real (FR-001..006)
- [x] T003 Initialize ledger from autocreator.md (136 IDs) (FR-001)
- [x] T004 Register governance.ledger_validator in tests/CMakeLists.txt
- [x] T005 Run gate and record evidence (SC-001..003)

## Dependencies

Tests before implementation; gate run after all tasks; evidence recorded last.
