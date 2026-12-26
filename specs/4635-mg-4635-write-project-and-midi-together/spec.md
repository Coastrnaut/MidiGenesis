# Feature Specification: Commands write the project and its MIDI together, the project first

**Feature Branch**: `feat/mg-4479-4635-lock-ref-write-order`

**Created**: 2026-12-26

**Status**: Draft

**Input**: User description: "MG-4635. A stop between two writes leaves a new file beside an old one: generate writes the MIDI
before the project; studio song create --out-dir writes song.mid before checking that it may write song.mgl; export
--routing writes the routing file before the MIDI files; mgl patch writes the plan before the project and mgl compile the
MIDI before the project. Research (JPEND SS.md, READY AFTER THESE SENTENCES) adds mgl fill, replaces the ledger's AC-1 ("both old or both
new", which two files cannot keep) with the order rule of US1, and adds AC-3. Builds on MG-4870's function that writes files together; MG-4870 joins first."

## Background

Each single file is written safely today (MG-161 FR-006); only the pair is not (4fd72c77b9):

| Command | Writes today | Place |
|---------|--------------|-------|
| generate | MIDI, then project | src/cli/main.cpp:811, :846 |
| studio song create --out-dir | song.mid, then checks and writes song.mgl | src/cli/studio/studio_song.cpp:984-993 |
| export --routing | routing file, then the MIDI files | src/cli/main.cpp:1420-1427 |
| mgl patch | plan (no backup), then project | src/cli/mgl_cli.cpp:892-893 |
| mgl fill | plan (no backup), then project | src/cli/mgl_cli.cpp:1202-1203 |
| mgl compile | MIDI, then project | src/cli/mgl_cli.cpp:721, :730 |

Two files at free paths can't be replaced in one step, so between two renames there is always a moment with one new and one
old file. The order decides what is lost. Worked example (research): `mgl patch` in place, plan P1 and project S1. Killed
after the first write today: plan P2 beside project S1, and P1 is gone (the plan is written without a backup); the next run is
refused with `mgl.tx.stale_revision`. With the project first: plan P1 beside project S2, S1 kept as the project's backup, so
P1 and S1 can be put back.

Second example: `song create --out-dir D` with D/song.mgl present and D/song.mid absent. Today song.mid is written, then
song.mgl is refused with "exists"; a second try with `--resume` is refused already at song.mid. With a paid provider the
output files are looked at only after the paid plan (:984); `--resume` does not pay again, so no money is lost, but the person
learns too late.

MG-4870 (branch feat/mg-4868-4870-files-true) brings the function that writes a set of files together: every file is written
in full beside its target first, then renamed into place in the order given, and a failed rename puts the earlier ones back.

## Clarifications

### Session 2026-12-26

- Q: What does "together" promise? → A: Only what files can do: all written in full first, then renamed one directly after
  the other in a fixed order. No text promises that two files change in one step (research).
- Q: How is "a stop between the renames" tested? → A: A test-only setting, `MG_TEST_STOP_AFTER_RENAMES=N`, read by the
  function that writes files together, ends the program at once after N renames, without clean-up, like a kill. It follows
  the existing `MG_TEST_NET_ISOLATION` pattern and does nothing when unset. Recorded as a reversible lead decision.
- Q: Does song create check its outputs before the first paid request? → A: Yes: folder there, writable, not the input, not
  existing unless --overwrite, before the first request (research AC-2).
- Q: What changes in tests/cli/mgl_pair_together.cmake (MG-4759)? → A: Its expected file list at line 118 gains
  song.mgl.bak, because the plan now keeps a backup when it is replaced; the reason is named in the test (agreed with the
  MG-4870 agent).
- Q: What happens to song create --resume when song.mid was written by an earlier stopped run? → A: The check of FR-003
  treats it like any existing file: refused without --overwrite, naming song.mid; with --overwrite it is replaced together
  with song.mgl. --resume itself does not pay again (unchanged).
- Q: Is the order of the printed lines part of AC-3? → A: Yes; the lines are printed after all renames, in today's order.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A stop leaves files that can be made whole (Priority: P1)

**Why this priority**: today a stop loses the only copy of the old plan.

**Independent Test**: each command run with `MG_TEST_STOP_AFTER_RENAMES` set to 0 and to 1; the files on disk are read after.

**Acceptance Scenarios**:

1. **Given** each of the six commands with existing outputs, **When** it stops before the first rename, **Then** all old files
   are there, unchanged, and no temporary file is left beside them. [planted: the rename of file 1 before file 2 is written]
2. **Given** generate, mgl compile and song create, **When** they stop after the first rename, **Then** the new project (for
   song create the new .mgl plan) is beside the old MIDI, and the next run of the same command makes the pair whole.
   [planted: today's order, MIDI first]
3. **Given** mgl patch and mgl fill in place, **When** they stop after the first rename, **Then** the new project is beside the
   old plan and the old project is kept as its backup; **When** they stop after the second rename, **Then** the old plan is
   kept as song.mgl.bak. [planted: the plan written without a backup]
4. **Given** export --routing, **When** it stops at any rename, **Then** a routing file is never left without its MIDI files:
   the routing file is renamed last. [planted: routing first]

---

### User Story 2 - A refused write leaves nothing new (Priority: P1)

**Acceptance Scenarios**:

1. **Given** a second output path that cannot be written, **When** any of the six commands runs, **Then** it is refused naming
   that file, and no new, changed or temporary file is left. [planted: only the first target checked]
2. **Given** `song create --out-dir D` with D/song.mgl present and no --overwrite, **When** it runs with a provider, **Then**
   it is refused naming song.mgl before the first request, and song.mid is not written. [planted: the check after the request]
3. **Given** a failure while the files are being prepared (full disk), **Then** the same as AS1.

---

### User Story 3 - Output is unchanged when nothing goes wrong (Priority: P1)

1. **Given** a run that succeeds, **Then** every file's bytes and the printed lines are as before (AC-3). [planted: a
   different order of the printed lines]

### Edge Cases

- The same path named for two outputs: refused by MG-4870's rule for equal paths before anything is written.
- Two programs at once: the last one wins, as today.
- song create --resume after a stopped run: an existing song.mid is refused without --overwrite, naming it.
- MG-4870 joins first; MG-4302 and MG-4327 follow in studio_song.cpp and keep these fields.
- MG-4792 later changes the patch and fill writer to take the plan along; this feature builds on the shared function, not
  on that branch.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: generate, mgl compile, mgl patch, mgl fill, studio song create with two output files, and export with --routing
  MUST write all their files in full beside their targets first, then rename them one directly after the other.
- **FR-002**: The order MUST be: the project (for song create its .mgl plan) first and the MIDI last; for patch and fill the
  project first and the plan second, with the old plan kept as song.mgl.bak (its path plus .bak) when it is replaced; for
  export the MIDI files first and the routing file last.
- **FR-003**: Every target MUST be checked before anything is written, and in song create before the first request: folder
  there, writable, not the input, not existing unless --overwrite; the plan's backup name is checked too.
- **FR-004**: A refusal or a failure while preparing MUST name the file and leave no new, changed or temporary file.
- **FR-005**: A successful run MUST write the same bytes and print the same lines as before.
- **FR-006**: No text MUST promise that two files change in one step; existing messages are kept.
- **FR-007**: A test-only setting MUST let a test end the program after a given number of renames; unset, it does nothing.
- **FR-008**: Each acceptance point MUST have a plant that turns its test red and green again after revert.

### Key Entities

- **Output set**: the files one command writes, in their rename order.
- **Backup**: the earlier file kept under its path plus ".bak" when the shared function is asked to keep it.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For 6 of 6 commands, a stop before the first rename leaves all old files and no temporary file.
- **SC-002**: For 6 of 6 commands, a stop after any rename leaves a state the next run or the backup makes whole; the old plan is
  never lost.
- **SC-003**: For 6 of 6 commands, a refused second output leaves nothing new.
- **SC-004**: Bytes and printed lines of a successful run are unchanged (AC-3).

## Assumptions

- MG-4870's shared function is merged before this feature is built; its rename order is the order of the list it is given.
