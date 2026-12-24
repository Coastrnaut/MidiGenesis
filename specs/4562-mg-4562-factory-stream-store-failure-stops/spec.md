# Feature Specification: A factory run whose stream cannot be stored sends nothing more, also with two or more jobs

**Feature Branch**: `spec/t1-parts` (part F, MG-4562)

**Created**: 2026-12-24

**Status**: Draft

**Input**: MG-4562 (audit list 13, MONEY): "A factory run whose stream.jsonl can't be stored stops before any further paid send, also with 2+ jobs while the after-send
usage read waits up to 300 s (MG-3930 FR-003)". Ledger AC-1: with two jobs and a slow usage read no paid send follows a failed store [planted].

**The gap in this version** (read in the code at e38055a034, not reproduced; the ledger's line numbers are of an older revision):

- The files of a reply that could not be stored are collected in `unsaved` right after the send (`src/ai/factory/factory_run.cpp:1160-1167`; `stream.jsonl` at :1164).
- The run is told to stop only much later, at :1548-1551 (`factory.reply_unsaved`), under the lock, after the record is built (:1383-1389) and after the after-send
  usage read of the subscription routes (:1464-1476). That read runs outside the lock and may take as long as the usage reader takes (Claude Code's `/usage`).
- With `--jobs 2` or more, another worker's `gate()` (:1095-1100, :981-1080) sees no halt meanwhile and starts the next paid send. MG-3930 FR-003 ("the run MUST stop before
  the next send") holds today only with one job, or when the read is quick.
- The existing two-job test (`tests/core_standalone/factory_run_check.cpp:1093-1112`) uses the mock route, which takes no after-send reading, so it cannot show this.

## Clarifications

### Session 2026-12-24

Autonomous run: each answer is the writer's careful default, not an answer of the owner.

- Q: Is the stop set for any unsaved file, or only for `stream.jsonl`? → A: For any file of the reply (reply, joined, stream), as MG-3930 collects them; the stream is the case the audit found, the rule is the same.
- Q: Does the after-send usage read still run for the held cell? → A: Yes, after the stop is set: the receipt is settled as today, so the spend is known; only new sends are stopped.
- Q: How does the binary test make the after-send read slow? → A: Through the fake Claude program's planted usage report (the fixtures of `cli.factory_auto_usage`) with a test-only delay of 5 s; never the real `claude` or the network. A test seam only; no product option.
- Q: Does a cell whose send started after the failure but before the old stop count as "under way"? → A: No such cell may exist after this feature; the test counts it as the fault.
- Q: Does the run stop or pause? → A: Stop with exit code 5, as MG-3930; a pause would invite a resume into a folder that does not take files.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - No paid send after a reply that could not be stored (Priority: P1)

**Why this priority**: the next song is paid for while the run folder no longer takes files; its text could be lost too.

**Independent Test**: planted subscription route, two jobs, cell 1's `stream.jsonl` blocked by a folder, the after-send usage read of cell 1 held for 5 s: exactly the
sends already under way when the store failed (cells 1 and 2) are made; cell 3 is never started.

**Acceptance Scenarios**:

1. **Given** two jobs and a slow after-send usage read, **When** cell 1's stream cannot be stored, **Then** no send starts after the failure is known, the run stops with
   `factory.reply_unsaved` and exit code 5, and the record of cell 1 holds the text (as MG-3930).
2. **Given** a send that was already under way, **Then** it finishes and is stored (MG-3930 FR-003).
3. **Given** one job, **Then** the behaviour is today's.

### User Story 2 - The stop is said at once (Priority: P2)

**Independent Test**: the same run: the `reply_unsaved` event is in `events.jsonl` before the after-send usage read of cell 1 ends.

**Acceptance Scenarios**:

1. **Given** the failure, **Then** the stop is recorded (event and halt) before the after-send usage read starts, and the line printed names the file and "the run stops".

### User paths (B13.6)

```
PATH      command: midigenesis_ws factory run --arm ARM.json --pool POOL.json --run DIR --auto-usage --jobs 2 (fake Claude Code program)
INPUT     4 cells; a folder stands where cell 1's stream.jsonl goes; the fake usage report answers cell 1's after-send read after 5 s
SEES      exit 5; line "cell 1: stream.jsonl could not be stored; its text is in the attempt's record.json; the run stops"
STORED    cells/001/attempt-1/record.json state held, code factory.reply_unsaved, unsaved[0].file stream.jsonl; no cells/003/attempt-1
KILL      kill during the 5 s wait, run the same PATH again: cell 1 is held (not resent), cell 3 not started until the folder takes files
NOT       the same run without the blocking folder: all 4 cells are sent
TEST      cli.factory_unsaved_two_jobs (new), gate tier, runs the midigenesis_ws binary
```
```
PATH      (core) factory run through the planted subscription route with a slow after-send reading (no window or command needed beyond the one above)
INPUT     jobs 2, cell 1 stream unsaved, after-send reading delayed until cell 2 asks the gate
SEES      RunResult code factory.reply_unsaved, exit 5, planted sends 2
STORED    as above
KILL      as above
NOT       jobs 1: 1 send (today)
TEST      core.factory_run (extended), gate tier; this one calls the runner, the binary path above is the user path
```

### Edge Cases

- The record itself cannot be written either: the stop of today (:1490, "the record could not be rewritten") still holds.
- A spend stop, a weekly stop or a login stop arrives at the same time: that code is kept (MG-3930 FR-003).
- A pause set by another worker: the unsaved stop wins, as today (:1548).
- An interleaved plan: it stops with the same code (MG-3930).
- The reply came without text: nothing is unsaved; nothing changes.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: As soon as a reply's file could not be stored, the runner MUST set the run's stop (`factory.reply_unsaved`, exit code 5) under the lock, before the
  record is finished and before any after-send usage read.
- **FR-007**: The rule MUST hold for every file of a reply that MG-3930 collects (reply, joined, stream); the after-send read of the held cell still settles its receipt after the stop is set.
- **FR-002**: No send MAY start after FR-001, whatever the number of jobs and however long the after-send read takes.
- **FR-003**: Sends already under way MUST finish and be stored as today; the held cell's text stays in its record (MG-3930).
- **FR-004**: The stop MUST be written as an event before the after-send read starts; the printed line and the record are those of MG-3930.
- **FR-005**: The codes of a stop that ends every arm keep their priority, as MG-3930 FR-003 says.
- **FR-006**: With one job the records and events MUST be as today, except that the event comes earlier.

### Tests and planted faults

| Req | Test (where it runs) | Planted fault |
|-----|------|------|
| FR-001, FR-002 | `cli.factory_unsaved_two_jobs` (new), gate, binary with the fake program, 5 s after-send read | the late stop of today (cell 3 sent) |
| FR-001, FR-002 | `core.factory_run` (extended), gate: planted subscription route, slow reading | the late stop of today |
| FR-003 | same tests: cell 2 stored, state replied | the going send cut |
| FR-004 | event order in `events.jsonl` | event after the read |
| FR-005 | `core.factory_run`: weekly stop at the same time keeps its code | the unsaved code overwrites it |
| FR-006 | existing `core.factory_run` unsaved cases (one job) unchanged | records changed |

### Key Entities

- **Unsaved stop**: halt `stopped`, code `factory.reply_unsaved`, exit 5, event `reply_unsaved` (as MG-3930).

## Success Criteria *(mandatory)*

- **SC-001**: In the planted two-job run, 0 sends start after the store failure (2 sends in all, cell 3 never started).
- **SC-002**: The stop event comes before the end of cell 1's after-send read in 1 of 1 runs.
- **SC-003**: One-job runs: the existing MG-3930 cases pass unchanged.

## Assumptions

- MG-3930 (passed) is not edited; this feature makes its FR-003 hold with several jobs.
- Same place, other ids: MG-4573 (usage headroom in the same gate), MG-4574, MG-4462 (part F), MG-4563 (Run page cost column), MG-3912.
- Promise texts for converge (A8): none new; the factory guide's sentence that a run stops when a file cannot be stored names `cli.factory_unsaved_two_jobs`.
