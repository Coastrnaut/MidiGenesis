# Feature Specification: A paid reply that could not be saved is never a finished song (MG-3930)

**Feature Branch**: `feat/factory-cli-continued`

**Created**: 2026-12-22

**Status**: Draft

**Input**: ledger MG-3930 (independent lock and save audit, finding 7) and the lead's messages of 2026-12-22 on the live stream file.

## Summary

The factory pays for a reply once. When its text cannot be stored, the song must not look finished and no further money may be spent
into the same full disk. The text is kept where it can still be kept, and the run stops with the reason. What Claude Code sends is
also stored while it arrives, so that a stopped program or a crash does not lose it.

## What exists today

- After a send the factory stores the raw answer (`stream.jsonl`), the text (`reply.txt`), for several replies `joined.txt`, and
  then the attempt's record (`record.json`).
- MG-3912 holds the cell when `reply.txt` or `joined.txt` cannot be stored, and later steps refuse a missing or changed text. The
  text is then lost and the run goes on with the next paid send.
- A failed save of `stream.jsonl` is not noticed. On the Claude Code route the replies are then read from nothing, so the last
  part of a song can count as the song.
- `stream.jsonl` is written only when Claude Code has ended.
- MG-3675: when `record.json` cannot be written, the attempt is uncertain, the run stops, and nothing is sent again by itself.

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is the recommended, conservative and reversible default (lead decision).

- Q: Is a song held when only `stream.jsonl` could not be stored, but its text was? → A: Yes. The stream is the only proof of how
  many replies there were, and a disk that refuses one file will refuse the next song.
- Q: What is kept in the record for a failed `stream.jsonl`? → A: The text of each reply, not the whole stream, which can be many
  megabytes and holds nothing else that a person needs.
- Q: What happens when writing the stream fails in the middle? → A: The answer goes on being read into memory. At the end the whole file
  is written once more. Only when that fails too is the song held.
- Q: May `factory run` go on after the disk has room again? → A: Yes, by a new `factory run`. It sends songs that were never sent; the
  held one needs a person.
- Q: What if the call itself failed or timed out and its stream could not be stored? → A: The cell keeps its own state and code (failed,
  refused or uncertain), because that says more than "not stored". The record names the file and the run stops all the same.
- Q: Is a held, unsaved song repaired by itself when the disk has room again? → A: No. The record holds the text for a person; the program
  neither writes it back nor imports it.
- Q: Does an unreadable stream file during the run stop the call? → A: No. The call is paid; it is read to its end.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An unsaved song is held, its text is kept, and the run stops (Priority: P1)

**Why this priority**: each lost text costs a second paid send, and every further send into a full disk is lost too.

**Independent Test**: a run of two songs in which one of the three files of the first song cannot be written.

**Acceptance Scenarios**:

1. **Given** `reply.txt` cannot be stored, **When** the reply came, **Then** the cell is held with `factory.reply_unsaved`, the counts and
   the run envelope do not call it finished, the record holds the text and its hash is `reply_sha256`, and the second song is not sent.
2. **Given** `joined.txt` cannot be stored, **When** two replies were joined, **Then** the same holds, and the record holds the joined text.
3. **Given** `stream.jsonl` cannot be stored, **When** a song came in two replies, **Then** it is held in the same way, its replies are read
   from memory, and the last part alone never counts as the song.
4. **Given** two songs are sent at once, **When** the text of one cannot be stored, **Then** the other one finishes and is stored, and
   no further song is sent.

### User Story 2 - Nothing can be written after the send (Priority: P1)

**Why this priority**: with a full disk the factory cannot even say what happened; it must not send again.

**Independent Test**: every write after the send fails.

**Acceptance Scenarios**:

1. **Given** no file can be written after the send, **When** the reply came, **Then** the attempt is uncertain, the run stops with `factory.io`
   and exit code 5.
2. **Given** that run, **When** `factory run` is started again, **Then** this song is not sent; only `factory rerun` sends it.

### User Story 3 - An older folder with a missing or changed text is not opened (Priority: P2)

**Why this priority**: the studio must not show half a song as the song.

**Independent Test**: a stored attempt whose `joined.txt` was removed, and one whose `reply.txt` was changed.

**Acceptance Scenarios**:

1. **Given** a record that names a joined text without its file, or a `reply.txt` that does not match its hash, **When** the person opens the
   song in the studio, **Then** it is refused, and the message names the file and says whether it is missing or changed.

### User Story 4 - The answer is stored while it arrives (Priority: P2)

**Why this priority**: a long song can take hours; the person wants to see that it is alive and keep what came.

**Independent Test**: a planted answer that pauses in the middle; the file is read during the pause.

**Acceptance Scenarios**:

1. **Given** a running Claude Code call, **When** a line has come, **Then** it is in `stream.jsonl` before the call ends.
2. **Given** an arm that allows continuation, **When** Claude Code continues by itself, **Then** `events.log` gets one line with the number of the
   continuation and its time, while the call is running.
3. **Given** any call, **When** it is made, **Then** the request and the arguments are the same as before this feature, and the finished
   `stream.jsonl` has the same bytes as before.

### Edge Cases

- The song was also cut off or continued (held by MG-3912): the code is `factory.reply_unsaved`, and the class still says what happened
  to the reply.
- The call failed, was refused or timed out: its state and code stay; the lost text is in the record and the run stops.
- There is no text to store (an empty reply) and `stream.jsonl` cannot be written: the cell stays failed as an empty reply, the record
  names the file, and the run stops.
- `reply-1.txt`, `reply-2.txt` and so on (MG-3912) are copies of what `stream.jsonl` holds. A failed save of one of them still
  holds the cell and stops the run (FR-001): a disk that refuses one file will refuse the next song.
- The mock route has no stream: nothing about it changes.
- Storing the usage after the send fails: as today.
- A line of the stream is not complete yet when the program ends: the file ends in the middle of a line; the reader already skips it.
- `events.log` cannot be written: as today it is not an error of the song.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When `stream.jsonl`, `reply.txt`, `joined.txt` or the own file of one reply (MG-3912) of a cell that would be replied or held cannot be stored, the cell MUST be
  `held` with `factory.reply_unsaved`. A failed, refused or uncertain cell MUST keep its state and code. No such cell may
  count as finished in the counts, the bench part, the run envelope or an import.
- **FR-002**: The record MUST name each file that could not be stored and MUST hold its text; for `stream.jsonl` the text of each reply.
- **FR-003**: After any cell with a file that could not be stored the run MUST stop before the next send with the code
  `factory.reply_unsaved` and exit code 5; an interleaved plan stops with it. A stop that ends every arm (weekly, credit, unknown limit, login) keeps its own code; a pause and a model limit do not. Sends that are already under way MUST finish
  and be stored.
- **FR-004**: The number of replies and their texts MUST be taken from the answer in memory, never from a file that could not be stored.
- **FR-005**: When the record cannot be stored either, the attempt MUST be uncertain and the run MUST stop with `factory.io` and exit code 5.
- **FR-006**: The held or uncertain cell MUST NOT be sent again by `factory run`; only `factory rerun` makes a new attempt.
- **FR-007**: The studio MUST refuse to open a song whose text file is missing or does not match its hash, and MUST name the file.
- **FR-008**: The answer of Claude Code MUST be stored while it arrives, at the latest one second after each line. A failure in the
  middle MUST NOT end the call; the whole file MUST be tried once more at the end.
- **FR-009**: For each continuation that Claude Code makes, the factory MUST write one line to `events.log` when it reads it, with the
  number of the continuation and the time.
- **FR-010**: Without a failed save the stored files and record fields MUST be as before; `events.log` differs only by the lines of
  FR-009. The request, the arguments and the environment of the call MUST NOT change.
- **FR-011**: `docs/cli/README.md` MUST name the code, what the record holds and what to do.
- **FR-012**: Tests MUST use the mock route and the planted stand-in only, and MUST fail for a build that ignores a failed save.

### Key Entities

- **Unsaved text**: the name of a file that could not be stored and the text that it should hold, inside the attempt's record.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 100% of planted failed saves the text can be read back from the record and its hash is right.
- **SC-002**: 0 songs are sent after a failed save in the same run.
- **SC-003**: 0 songs with a failed save count as finished.
- **SC-004**: Every earlier factory test passes unchanged.
- **SC-005**: A line of a running answer can be read from the file within 1 second.

## Assumptions

Lead decisions (reversible):

- The run stops also when only one file failed and the next one might succeed: a stopped run costs nothing, a lost song does.
- The text in the record is plain text, as in `reply.txt`; it is never shown in `events.log` or on the screen.
- Depends on MG-3912 (class and text rules), MG-3675 (uncertain attempts) and MG-3681 (the ask view).
- Studio sends outside the factory are not changed.
