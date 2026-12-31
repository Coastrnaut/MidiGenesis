---
description: "Task list for MG-5347: a dry run names the content hash that the real run stores"
---

# Tasks: A dry run names the content hash that the real run stores

**Input**: `specs/5347-mg-5347-dry-run-content-hash/`. **Tests**: required and first.
**Rule**: a task is ticked only from a build or test log, which its line then names.

## Phase 1: User Story 1 - The dry run of lyric fit names what would be stored (P1, MVP)

**Goal**: equal hashes. **Independent test**: core.mg4123.cli. No setup or foundation is needed.

- [ ] T001 [US1] Hashes of dry run, frame and real run, nothing changed, no version id, and the refusal of the same words, in `tests/cli/studio/lyric/mg4123_lyric_fit_cli_check.cpp` (FR-001 to FR-005); red at the commit of the tests
- [ ] T002 [US1] Lyric fit's case compares the hash in `tests/cli/studio/parity/parity_check.cpp` (FR-006); red at the commit of the tests
- [x] T003 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: core.mg4123.cli no. 460, cli.r6_studio_repeat_identity no. 4608, cli.r6_parity_execute no. 4607 Passed) Let the dry run make the version in the scratch copy in `src/cli/studio/studio_lyric.cpp` (FR-001 to FR-005)

## Phase 2: User Story 2 - The test compares the hash of the private marks' commands (P2)

**Goal**: the proof exists. **Independent test**: cli.r6_studio_repeat_identity.

- [x] T004 [US2] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: cli.r6_studio_repeat_identity no. 4608, cli.r6_parity_execute no. 4607 Passed) The cases private add, remove and settle compare the frame's hash and the report in `tests/cli/studio/parity/parity_check.cpp` (FR-006, FR-007)

## Phase 3: Polish

- [x] T005 (a text; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d: studio_lyric.cpp:120 and command-catalog.md:14679) Say in the output's description which fields a dry run leaves out: `src/cli/studio/studio_lyric.cpp` and `tests/resources/generated/reference/cli/command-catalog.md`
- [x] T006 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: core.mg4123.cli no. 460, cli.r6_studio_repeat_identity no. 4608, cli.r6_parity_execute no. 4607 Passed) Build and run the test selection of `quickstart.md` green

## Dependencies

T001, T002 and T004 first, then T003 and T005; T006 last.
