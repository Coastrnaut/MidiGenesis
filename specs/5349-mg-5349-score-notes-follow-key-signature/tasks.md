# Tasks: Score notes follow the key signature

**Input**: Design documents from `specs/5349-mg-5349-score-notes-follow-key-signature/`

**Tests**: written first and committed before the fix.

A task box is ticked only when a build or test log proves it (TICK-RULE.md); the log and its sha are named beside it.

## Phase 1: Setup

- [x] T001 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: core.mg5349.* nos. 782-786 Passed) Register the test program `mg5349_score_spelling_check` with the five cases `core.mg5349.score_spelling.sharps`, `.keys`, `.modes`, `.changes` and `.chords` in tests/core/CMakeLists.txt

## Phase 2: Foundational

None: no shared part has to exist first.

## Phase 3: User Story 1 - A song in F# major can be read (P1)

**Independent test**: `core.mg5349.score_spelling.sharps`

- [x] T002 [US1] (independent reader: C:/GIT/MidiGenesis-tmp/closeout/reads-494-b.md, sha256 edaf57e0d3; gate 38, run 20261231T112840Z, no. 787 Passed) Test `sharps` in tests/core_standalone/mg5349_score_spelling_check.cpp: names and octaves of the seven notes in F# major and in the minor key on D#, no finding of the notation check; red before T005 (FR-001, FR-006, SC-001) (decision 494: judged by the reader's report reads-494-b.md; no red run seen)

## Phase 4: User Story 2 - One rule for major, minor and their relatives (P1)

**Independent test**: `core.mg5349.score_spelling.keys`, `.changes` and `.chords`

- [x] T003 [US2] (independent reader: C:/GIT/MidiGenesis-tmp/closeout/reads-494-b.md, sha256 edaf57e0d3; gate 38, run 20261231T112840Z, no. 788 Passed) Test `keys` in tests/core_standalone/mg5349_score_spelling_check.cpp: twelve notes in the nine scales on every root, no spelling mistake, notes outside the signature as before, and the earlier rule as a planted fault for exactly nine keys; red before T005 (FR-001, FR-002, SC-002) (decision 494: judged by the reader's report reads-494-b.md; no red run seen)
- [x] T004 [US2] (independent reader: C:/GIT/MidiGenesis-tmp/closeout/reads-494-b.md, sha256 edaf57e0d3; gate 38, run 20261231T112840Z, no. 790 and 791 Passed) Tests `changes` (C major to F# major, a note held from E flat major into E major) and `chords` (a chord without a text, one with its own text) in the same file; red before T005 (FR-003, FR-004) (decision 494: judged by the reader's report reads-494-b.md; no red run seen)
- [x] T005 [US1] [US2] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: core.mg5349.* nos. 782-786 Passed) `Spelling`, `spellingOf` and `spell` in src/export/package.cpp, used for notes, held notes and chord symbols (FR-001 to FR-004, FR-006)

## Phase 5: User Story 3 - The other scores stay as they are (P1)

**Independent test**: `core.mg5349.score_spelling.modes`, `core.musicxml_fidelity_standalone`, `core.mg4194.key_signature`

- [x] T006 [US3] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: core.mg5349.* nos. 782-786 Passed) In tests/core_standalone/mg5349_score_spelling_check.cpp, case `keys`: the 99 other keys of the nine scales keep every name; case `modes`: the 168 keys of the 14 other scales keep every name, C# dorian by name (FR-002, FR-007, SC-003); green before and after T005
- [x] T007 [US3] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: core.musicxml_fidelity_standalone no. 836, core.mg4194.key_signature no. 781 Passed) The pinned score hashes in tests/core_standalone/musicxml_fidelity_check.cpp and the signatures in tests/core_standalone/mg4194_key_signature_check.cpp pass unchanged (FR-005, FR-007, SC-003)

## Phase 6: Polish

- [x] T008 [P] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log Passed, the same tests) A note held over a key change replaces F# major in tests/cmake/production_song.cmake, tests/cmake/score_check.cmake, tests/cli/studio/album_export/studio_album_export_check.cpp, tests/core_standalone/mg4292_muted_part_mcp_check.cpp and tests/gui/test_mg4292_muted_part_window.cpp; amendment 003 in specs/1529-mg-1529-exported-midi-or-package-musician-guard/amendments/003.md (FR-008)
- [x] T009 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 is a full run, green with the moved lines of research.md R4, log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log) The list of moved lines in specs/5349-mg-5349-score-notes-follow-key-signature/research.md agrees with the first full test run (FR-009)
- [x] T010 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: core.mg5349.* nos. 782-786, core.musicxml_fidelity_standalone no. 836, core.mg4194.key_signature no. 781 Passed) The commands of specs/5349-mg-5349-score-notes-follow-key-signature/quickstart.md pass in a gate

## Dependencies

T001 to T004 and T006 before T005; T008 with T005; T007, T009 and T010 need a build. Stories 1 and 2 share T005.

## Parallel example

T008 touches other files than T002 to T006 and can be written beside them.

## Implementation strategy

Story 1 alone would already repair the reported key. The rule of T005 repairs all keys at once, so there is one step.
