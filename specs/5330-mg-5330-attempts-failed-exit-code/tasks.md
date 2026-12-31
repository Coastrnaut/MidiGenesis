---
description: "Task list for MG-5330: every attempt failed ends with the exit code of a refused plan"
---

# Tasks: Every attempt failed ends with the exit code of a refused plan

**Input**: `specs/5330-mg-5330-attempts-failed-exit-code/`. **Tests**: required and first.
**Rule**: a task is ticked only from a build or test log, which its line then names.

## Phase 1: User Story 1 - A script sees that the plan is at fault (P1, MVP)

**Goal**: exit 5. **Independent test**: the best-of-N check of MG-1406. No setup or foundation is needed.

- [x] T001 [US1] (red at 3ad905a1f7: C:/GIT/MidiGenesis-tmp/closeout/red-MG-5330-3ad905a1f7.log, sha256 0eaa0c4e7e: cli.studio_song.best_of_n_plan Failed with exit 1, best_of_n_check.cpp:286; green in gate 37, run 20261231T091106Z at 68740bde79, C:/GIT/MidiGenesis-tmp/evidence-backup-g37/test-product.log, sha256 78a706ac24: no. 447 Passed, the same test file; independent reader: met, C:/GIT/MidiGenesis-tmp/closeout/reads-low-1-fixed-1231.md, section MG-5330, sha256 7a7634b9c5, read at 8bac560fe5) Ask for exit 5 and the unchanged message in `tests/cli/studio/song/best_of_n_check.cpp` (FR-001, FR-002); red at the commit of this test
- [x] T002 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: core.r6_studio_exit_codes no. 399 Passed) Ask the table for 5 in `tests/cli/studio/core/studio_core_check.cpp` (FR-001)
- [x] T003 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: cli.studio_song.best_of_n_plan no. 445, core.r6_studio_exit_codes no. 399 Passed) Add the row in studioErrorCodes and exitCodeFor in `src/cli/studio/studio_core.cpp` (FR-001)
- [x] T004 [P] [US1] (a text; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d: docs/cli/README.md:3886, :4674) Add the row to the table "Error codes" in `docs/cli/README.md` (FR-003)

## Phase 2: Polish

- [x] T005 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: cli.studio_song.best_of_n_plan no. 445, core.r6_studio_exit_codes no. 399 Passed) Build and run the test selection of `quickstart.md` green

## Dependencies

T001 and T002 first (red), then T003; T004 at any time; T005 last.
