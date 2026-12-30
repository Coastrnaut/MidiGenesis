# Feature Specification: A recorded session keeps no output that holds a key

**Feature Branch**: `feat/g18-audit-faults-3` (ledger id MG-5348, spec folder `specs/5348-mg-5348-session-keeps-no-key-shaped-bytes`)

**Created**: 2026-12-29

**Status**: Draft

**Input**: MG-5348; row MG-957 of the test audit (`audit-700/open-rows.tsv`). MG-957 FR-007: no model text, credential or home folder path in any file of
a session.

## Background (facts at 50381219bd)

An operator session records every program that a research run starts. Beside the record, which holds only hashes and sizes, it keeps the bytes
themselves in the folder `blobs`: what a program printed, the files it wrote, and the files that the operator placed. A later replay compares with
them.

A key in an argument is refused before anything starts. The kept bytes are never looked at. A program that prints a key, or a file that holds one,
leaves the key in the session for good. Two programs write sessions: `mg_evidence op`, and the client that experiment scripts import.

## Clarifications

### Session 2026-12-29

Autonomous run: each question is answered with a documented default (reversible).

- Q: What counts as a key? → A: The four shapes that the check of the arguments knows: `sk-ant-`; `sk-` with 20 or more letters, digits, `_` or
  `-`; `bearer` with a value; `AKIA` with 16 capitals or digits. The check's other two rules (names of options, long mixed runs) aren't used: a
  song has fields such as `key`, and ordinary data has long runs.
- Q: Keep the bytes with the key blacked out? → A: No, they aren't kept at all. A kept file is named by its own hash, and a changed copy would break
  that.
- Q: Does the record change? → A: No. Hash and size of the true bytes stay in it.
- Q: What can a replay then not do? → A: It still finds equal output by its hash. Where output differs in a harmless field such as a time, it
  needs the kept bytes; without them it reports a mismatch, never a false match. An operator's file that is gone from the scratch folder, or was changed
  there by a later step, can't be placed again, and the replay says so with the present words.
- Q: Home folder paths? → A: Open. MG-957 FR-007 forbids them too, and `session.json` and `blobs` can hold them. The owner is asked
  (`closeout/words-g18.md`); this feature neither changes that rule nor meets that part of it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A key in an output doesn't stay in the session (Priority: P1)

**Why this priority**: a key would lie unnoticed in a folder that is kept.

**Independent Test**: sessions with planted, false keys of all four shapes, written by both programs.

**Acceptance Scenarios**:

1. **Given** a song file whose title has the shape of a key, placed in the scratch folder, **When** a recorded program prints that title, **Then** the
   key is in no file of the session outside its folder `scratch`, and the record names hash and size of the output.
2. **Given** a song with an ordinary title, **When** the same is done, **Then** its output is kept as before.
3. **Given** the same steps in both programs, **When** the kept files, the list of placed files and the state of the scratch folder are compared,
   **Then** they are equal byte for byte.

### User Story 2 - The session can still be replayed (Priority: P2)

**Why this priority**: a session counts as evidence only when its replay matches.

**Independent Test**: the replay of those sessions.

**Acceptance Scenarios**:

1. **Given** such a session with its scratch folder, **When** it is replayed, **Then** the replay matches.
2. **Given** the placed file is gone from the scratch folder or was changed there later, **When** it is replayed, **Then** the replay stops and names the file.
3. **Given** a session whose script transcript holds a key, **When** it is replayed in the session's own folders `replay-scratch` and `replay-check`, **Then** the
   replay matches and afterwards neither folder holds the key.

### Edge Cases

- The folder `scratch`, and a folder that the operator names for a replay (`--fresh`), hold the operator's files at work; they aren't looked at and aren't changed.
- A replay's own working copies (`replay-scratch`, `replay-check`) are needed while it runs. Those that hold a key are deleted when it ends, also after a refusal; after
  a crash they stay until the next replay.
- An ordinary text such as "bearer of news" has the shape too. Its output isn't kept; the consequence is the one for a replay above.
- Sessions recorded earlier are not searched or changed.
- A key split over two outputs, packed (zip) or written as UTF-16 isn't found. File names and `plan.json` aren't searched.
- `sk-` counts anywhere in a word: "task-" with 20 more letters, digits or hyphens has the shape too.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Bytes that hold one of the four key shapes MUST NOT be written to `blobs`, whether printed, written by a program or placed by the operator.
- **FR-002**: The record MUST stay the same: hash and size of the true bytes, and no hint of the value.
- **FR-003**: Both programs that write sessions MUST decide alike and write the same files.
- **FR-004**: All other bytes MUST be kept as before.
- **FR-005**: A replay MUST NOT report a match that it can't show, and MUST match when the output is equal.
- **FR-007**: A request that is refused MUST be asked for a key before anything else, in both programs, so that its words aren't written down with the key.
- **FR-008**: When a replay ends, its working copies in the session MUST hold no key.
- **FR-006**: Nothing about a withheld output MUST be printed or logged that repeats any part of the value.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Planted keys found in the session outside its folder `scratch`: 0 of 4 shapes, in both programs, also after a replay and after a refused unknown command
  (before: 4 of 4).
- **SC-002**: Files that differ between the two programs: 0.
- **SC-003**: The replay of such a session matches in 2 of 2 programs, and names the missing or changed file in 2 of 2 tries.

## Assumptions

- The shapes are the known ones; this is redaction, not a guarantee (as MG-737 says of the arguments).
- Text of a model isn't looked for: recorded sessions use only offline, mock and replay providers.
- The comparison of both programs runs where Python is present; the gate's own run checks the program `mg_evidence op`.
- The person isn't told at once that an output wasn't kept; no new words are shown.
