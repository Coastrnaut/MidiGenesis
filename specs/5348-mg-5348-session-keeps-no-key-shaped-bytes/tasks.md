---
description: "Task list for MG-5348: a recorded session keeps no output that holds a key"
---

# Tasks: A recorded session keeps no output that holds a key

**Input**: `specs/5348-mg-5348-session-keeps-no-key-shaped-bytes/`. **Tests**: required and first.
**Rule**: a task is ticked only from a build or test log, which its line then names.

## Phase 1: User Story 1 - A key in an output doesn't stay in the session (P1, MVP)

**Goal**: no planted key outside the scratch folder. **Independent test**: governance.r6_operator_transcript_redaction. No setup or foundation is needed.

- [ ] T001 [US1] Four planted shapes, an ordinary title, and equal files of both programs, in `tests/r6/operator/transcript/transcript_redaction.cmake` (FR-001 to FR-004, FR-006); red at the commit of the test
- [x] T002 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: evidence.op_transcript_redaction no. 3477 Passed) Name the test for the four shapes in `tools/evidence/secret.h` and `tools/evidence/secret.cpp` and ask it in `tools/evidence/op_child.cpp` (FR-001, FR-002)
- [ ] T003 [US1] The same rule in `scripts/experiments/studio.py` (FR-003)

## Phase 2: User Story 2 - The session can still be replayed (P2)

**Goal**: equal output matches, a missing file is named. **Independent test**: the same.

- [ ] T004 [US2] Replay of both sessions, and of one without its placed file, in `tests/r6/operator/transcript/transcript_redaction.cmake` (FR-005)

- [ ] T007 [US1] An unknown command with a key, in `tests/r6/operator/transcript/transcript_redaction.cmake`, then the order of the questions in `scripts/experiments/studio.py` (FR-007)
- [x] T008 [US2] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: evidence.op_transcript_redaction no. 3477 Passed) A replay in the session's own folders, in `tests/r6/operator/transcript/transcript_redaction.cmake`, then the clean-up in `tools/evidence/op_replay.cpp` (FR-008)

## Phase 3: Polish

- [x] T005 (a text; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d: op-cli.md:57, :80) Say in `docs/lab/engineering/rounds/round6/operator/op-cli.md` what isn't kept
- [ ] T006 Build and run the test selection of `quickstart.md` green

## Dependencies

T001 and T004 first, then T002, T003 and T005; T006 last. The home folder paths of MG-957 FR-007 are no task here: the owner decides first.
