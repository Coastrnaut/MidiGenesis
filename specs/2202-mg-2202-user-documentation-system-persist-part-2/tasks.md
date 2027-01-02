# Tasks: A patch that fails leaves the song unchanged

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [quickstart.md](quickstart.md)

Nothing is left to build: no setup and no foundation tasks. The code came with MG-155, MG-159 and MG-144. The boxes stay
open until an independent reader confirms them in a written report.

## Phase 1: User Story 1 - A refused patch does no harm (P1)

**Goal**: a patch is applied as a whole or not at all.

**Independent test**: the three tests of [quickstart.md](quickstart.md).

- [ ] T001 [US1] Code: PATCH statements change a copy that replaces the song only after the last directive (FR-001, FR-002), `applyPatches()` in `src/mgl/patch.cpp`
- [ ] T002 [US1] Code: operations change a copy of the project in the same way (FR-001, FR-002), `applyTransactionImpl()` and `runOps()` in `src/mgl/transaction.cpp`
- [ ] T003 [US1] Test: `atomicityAtEveryPosition` puts a bad operation at each place, the last too (FR-001, FR-002, SC-001), in `tests/unit/test_mgl_transaction.cpp`; `test_mgl_transaction` Passed in gate 42
- [ ] T004 [US1] Test: `locksRefuseAndLeaveScoreUnchanged` and `randomPatchProperty` compare the song after a refused PATCH (FR-001, SC-002), in `tests/unit/test_mgl_patch.cpp`; `test_mgl_patch` Passed in gate 42
- [ ] T005 [US1] Register: entry T20 in `docs/architecture/threat-register.json` and its page `tests/resources/generated/engineering/security/threat-model.md` list the tests (FR-003, SC-003); `governance.threat_model` Passed in gate 42

## Dependencies

None; the five can be read in any order. Log: `.autonomy/evidence/MG-1807/20270101T234137Z/test-product.log`.
