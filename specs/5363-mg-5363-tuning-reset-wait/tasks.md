# Tasks: A key tuning is not used while another part plays its key (MG-5363)

**Input**: Design documents from `specs/5363-mg-5363-tuning-reset-wait/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/key-tuning.md

Boxes are ticked from a build or test log, or from a reader's written report, with the source named.

## Phase 1: Setup

No setup: one existing function and one existing test.

## Phase 2: Foundational

None.

## Phase 3: User Story 1 - Every note out of tune is named (Priority: P1)

**Goal**: no key tuning reaches another part's note, and a note that wasn't kept is counted.

**Independent Test**: `backlog.cap_0501.ac01_fix_remaining_midi_export_drop`.

### Tests for User Story 1 (written first; they fail on the code before T003)

- [x] T001 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: backlog.cap_0501.ac01 no. 774, mgl.tuning_table.* nos. 5156-5158 Passed) In tests/core_standalone/tuning_gap_kept_check.cpp add version 1 cases in which another part's note starts on the key during
  the wait (SC-001), exactly at its end (edge case), and after it (SC-002, passes before and after).
  Note: Written in c108d49955, syntax check only; not run yet.
- [x] T002 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: backlog.cap_0501.ac01 no. 774, mgl.tuning_table.* nos. 5156-5158 Passed) In tests/core_standalone/tuning_gap_kept_check.cpp add version 1 cases with a third note of the part on the key: a chain of
  overlaps with another part's note in its last piece (edge case), and a third note with its own bend and no other part (SC-003).
  Note: Written in c108d49955, syntax check only; not run yet.

### Implementation for User Story 1

- [x] T003 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: backlog.cap_0501.ac01 no. 774, mgl.tuning_table.* nos. 5156-5158 Passed) In `tuneByKey`, src/midi/tuning_table.cpp, work out `resetAt` before the two checks and use it in both in place of the note's
  end (FR-001); a refused note goes the way of today's refused notes (FR-002).
  Note: Written in 93ff0f0dc5, syntax check only; waits for T004.
- [x] T004 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: backlog.cap_0501.ac01 no. 774, mgl.tuning_table.* nos. 5156-5158 Passed) Run `backlog.cap_0501.ac01_fix_remaining_midi_export_drop` and `mgl.tuning_table.*` from a build with T001 to T003: all pass,
  the recorded hash and the version 3 cases unchanged (FR-003, FR-004, SC-004).

## Phase 4: Polish

- [x] T005 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: backlog.cap_0501.ac01 no. 774, mgl.tuning_table.* nos. 5156-5158 Passed) Renew the lines of tests/core_standalone/tuning_gap_kept_check.cpp in tests/test-audit.tsv if the list check asks for it (integration
  builder, from a configured tree).

## Dependencies

T001 → T002 → T003 → T004 → T005; T001 and T002 share one file, so there is no parallel work.

## Implementation Strategy

One story, one commit for the tests and one for the code. MVP: Phase 3.

## Phase 5: Convergence

From the converge report of an outside reader (C:/GIT/MidiGenesis-tmp/closeout/converge-5363.md, 2026-12-30).

- [x] T006 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: backlog.cap_0501.ac01 no. 774, mgl.tuning_table.* nos. 5156-5158 Passed) In tests/core_standalone/tuning_gap_kept_check.cpp make the case "another part in a longer chain" prove the chain: all three notes on key 62 without a channel (the part's 61 at 0..1080 instead of 0..480), another part's note at 900, expected 0 tuned by key and 3 not kept; and the same notes without the other part, expected 2 and 1, per spec edge case "three or more notes" (partial)
  Note: written, syntax check only; not run yet.
- [x] T007 [US1] State in spec.md FR-001 and contracts/key-tuning.md whether a note of a drum part (channel 10) counts as another part's note; today it doesn't, because `plan` in src/midi/tuning_table.cpp leaves drum parts out, per FR-001 (partial)
  Note: a text; independent reader: "done as worded", C:/GIT/MidiGenesis-tmp/closeout/reads-5363.md, sha256 63946946d8, read at f1a31053e2; the owner's answer of 12-30 21:08, closeout/owner-answers-gate-17.txt.
