---
description: "Task list for MG-5346: a bundle export isn't stopped by a Mac's hidden files beside its own files"
---

# Tasks: A bundle export isn't stopped by a Mac's hidden files beside its own files

**Input**: `specs/5346-mg-5346-bundle-ignores-appledouble/`. **Tests**: required and first.
**Rule**: a task is ticked only from a build or test log, which its line then names.

## Phase 1: User Story 1 - A bundle on a Mac's stick can be exported again (P1, MVP)

**Goal**: such a bundle is replaced. **Independent test**: export.bundle_safety. No setup or foundation is needed.

- [ ] T001 [US1] Case replace_mac_files in `tests/export/bundle_safety/bundle_interrupted_cases.cpp` and `expected.txt` (FR-001, FR-003); red at the commit of the tests
- [x] T002 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: export.bundle_safety no. 4683 Passed) Pass over the Mac's hidden file of a bundle's own file in `src/export/bundle_recovery.cpp` (FR-001, FR-002)

## Phase 2: User Story 2 - Nothing foreign is deleted (P1)

**Goal**: every other `._` entry still stops the export. **Independent test**: export.bundle_safety.

- [x] T003 [US2] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: export.bundle_safety no. 4683 Passed) Cases replace_mac_foreign_files, replace_mac_name_own_content and replace_mac_name_folder in `tests/export/bundle_safety/bundle_interrupted_cases.cpp` and `expected.txt` (FR-002, FR-004)

## Phase 3: Polish

- [x] T004 (a text; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d: bundle_recovery.h:33) Name the rule in the comment of `src/export/bundle_recovery.h`
- [x] T005 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: export.bundle_safety no. 4683 Passed) Build and run the test selection of `quickstart.md` green

## Dependencies

T001 and T003 first (T001 red), then T002 and T004; T005 last.
