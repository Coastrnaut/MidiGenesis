# Tasks: Promoting a draft makes one version of the song

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [quickstart.md](quickstart.md)

Nothing is left to build: no setup and no foundation tasks. The code came with MG-368, MG-834 and MG-4704. T001 to T005 stay
open until an independent reader confirms them in a written report. T006 is a run that hasn't been done.

## Phase 1: User Story 1 - Take the draft over in one step (P1)

**Goal**: one promotion, one version, equal to the draft when main hasn't moved.

**Independent test**: the test of [quickstart.md](quickstart.md).

- [ ] T001 [US1] Code: a promotion stores one version, with its record in the same step (FR-001, FR-003), and takes the draft's song as it is when main hasn't moved (FR-002), `promoteDraft` in `src/orchestration/collaborative_mode.cpp`
- [ ] T002 [US1] Test: `checkFastForwardPromotion` compares the content hash of main and draft (FR-002, SC-002), in `tests/core_standalone/collaborative_mode_check.cpp`; `core.collaborative_mode` Passed in gate 42
- [ ] T003 [US1] Test: `checkPromotionRecordedWithTheVersion` counts one version more, and none after a failed store (FR-001, FR-003, SC-001, SC-003), in `tests/core_standalone/collaborative_mode_check.cpp`; Passed in gate 42
- [ ] T004 [US1] Test: `checkPartialPromotion` and `checkSameAsMergeFromBranch` keep main's own edits and locked notes and name what was left out (FR-004), in `tests/core_standalone/collaborative_mode_check.cpp`; Passed in gate 42
- [ ] T005 [US1] Planted fault, run on 2027-01-01 for MG-4704: the record in a step of its own turns `core.collaborative_mode` red, green again without it (FR-003), `C:/GIT/MidiGenesis-tmp/closeout/plant-MG-4704-4704-fr009-record-after-the-commit.log` (sha256 a47c05f92c)
- [ ] T006 [US1] Planted faults, not run yet (SC-004), each in `promoteDraft` in `src/orchestration/collaborative_mode.cpp`, one at a time: a second version stored after the promotion turns `checkPromotionRecordedWithTheVersion` red at the count; an unmoved main that gets a song other than the draft's turns `checkFastForwardPromotion` red at the hash; green again without them; name the logs here

## Dependencies

T001 to T005 can be read in any order. T006 needs a build slot; the faults are taken out again. Log of the green run:
`.autonomy/evidence/MG-1807/20270101T234137Z/test-product.log`.
