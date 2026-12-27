# Feature Specification: A factory run whose stream cannot be stored sends nothing more, also with two or more jobs

**Feature Branch**: `spec/t1-parts` (part F, MG-4562)

**Created**: 2026-12-24

**Status**: Draft

**Input**: MG-4562 (audit list 13, MONEY): "A factory run whose stream.jsonl can't be stored stops before any further paid send, also with 2+ jobs while the after-send
usage read waits up to 300 s (MG-3930 FR-003)". Ledger AC-1: with two jobs and a slow usage read no paid send follows a failed store [planted].

**The gap in this version** (read in the code at e38055a034, not reproduced; the ledger's line numbers are of an older revision; code places in plan.md, "Code places"):

- The factory knows right after the send that a file of the reply could not be stored.
- The run is told to stop only much later: after the song's record is built and after the usage reading that a subscription route takes after each song. That
  reading may take as long as Claude Code's `/usage` takes.
- With `--jobs 2` or more, another job sees no stop meanwhile and starts the next paid song. MG-3930 FR-003 ("the run MUST stop before the next send") holds today
  only with one job, or when the reading is quick.
- The existing two-job test uses the mock route, which takes no reading after the song, so it cannot show this.

## Clarifications

### Session 2026-12-24

Autonomous run: each answer is the writer's careful default, not an answer of the owner.

- Q: Is the stop set for any unsaved file, or only for `stream.jsonl`? → A: For any file of the reply (`reply.txt`, `joined.txt`, each `reply-N.txt`, `stream.jsonl`), as MG-3930 collects them (docs/cli/README.md:1156-1158); the stream is the case the audit found, the rule is the same.
- Q: Does the after-send usage read still run for the held cell? → A: Yes, after the stop is set: the receipt is settled as today, so the spend is known; only new sends are stopped.
- Q: How does the binary test make the after-send read slow? → A: Through the fake Claude program's planted usage report (the fixtures of `cli.factory_auto_usage`) with a test-only delay of 5 s; never the real `claude` or the network. A test seam only; no product option.
- Q: Does a cell whose send started after the failure but before the old stop count as "under way"? → A: No such cell may exist after this feature; the test counts it as the fault.
- Q: Does the run stop or pause? → A: Stop with exit code 5, as MG-3930; a pause would invite a resume into a folder that does not take files.

### Session 2026-12-25

The lead's ruling, after an outside read found that a reason to stop could come while another job was inside its wait before a send.

- Q: Which reasons to stop are looked at again after a wait before a start? → A: All of them: STOP, PAUSE, another runner, the consent, Offline, another model of an alias arm, and a reply that could not be stored (or any other stop of this run).
- Q: After which waits? → A: Every one: the usage reading before a song, the wait for a usage reset, and the check of the program between the booking of a song and its start.
- Q: What happens to a song that was already booked when the stop comes? → A: It gets an attempt with state `refused` and code `factory.run_stopping`; nothing was sent, and only `factory rerun` sends it again. A song that was not booked is untouched.
- Q: What does a run started again after a kill do with the song whose reply was being settled? → A: It shows the song as uncertain and never sends it again by itself; the other songs go on.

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

**Independent Test**: the same run: the new `reply_unsaved` event is in the run's `events.log` before the after-send usage read of cell 1 ends.

**Acceptance Scenarios**:

1. **Given** the failure, **Then** the stop is recorded (event and halt) before the after-send usage read starts, and the line printed names the file and "the run stops".

### User Story 3 - Nothing starts after a wait once the run was told to stop (Priority: P1)

**Why this priority**: a person who presses Stop or Pause, or withdraws the consent, during a wait still paid for one more song.

**Independent Test**: the reason to stop is set by the test at the moment of the wait (during the usage reading, right after the reset wait, during the check of the
program): 0 further sends each time.

**Acceptance Scenarios**:

1. **Given** the usage is being read before a song, **When** STOP, PAUSE or Offline is set, the consent is withdrawn, or another job's song gives a reason to stop,
   **Then** the song is not booked and nothing is sent.
2. **Given** the run waited for a usage reset, **When** one of these comes after the wait's own last look, **Then** no song is booked or sent.
3. **Given** a song is booked and the program is being checked, **When** one of these comes, **Then** Claude Code is not started, the attempt says `refused` with
   `factory.run_stopping` (Offline keeps its own code), and the run ends with the code of the reason.

### User paths (B13.6)

```
PATH      command: midigenesis_ws factory run --arm ARM.json --pool POOL.json --run DIR --auto-usage --jobs 2 (fake Claude Code program)
INPUT     4 cells; a folder stands where cell 1's stream.jsonl goes; the fake usage report answers cell 1's after-send read after 5 s
SEES      exit 5; line "cell 1: stream.jsonl could not be stored; its text is in the attempt's record.json; the run stops"
STORED    cells/001/attempt-1/record.json state held, code factory.reply_unsaved, unsaved[0].file stream.jsonl; no cells/003/attempt-1
KILL      kill during the 5 s wait, run the same PATH again: cell 1 is not resent and shown as uncertain (exit 3); cells 3 and 4 are each sent once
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

```
PATH      command: midigenesis_ws factory run ... --auto-usage --jobs 1 (fake Claude Code program that starts another file, so its version is asked before every song)
INPUT     cell 1 sent; STOP or PAUSE is set, or consent.json is replaced, while the program is checked for cell 2
SEES      exit 5 with factory.stop_file, or exit 4 with factory.pause_file or consent.stale
STORED    cells/002/attempt-1/record.json state refused, code factory.run_stopping, no stream.jsonl; no cells/003
KILL      as MG-4462's path: the same command again sends nothing for cell 2 by itself
NOT       no STOP, PAUSE or change: 3 sends (the same test's NOT case)
TEST      cli.factory_hold_before_start (extended), gate tier, runs the midigenesis_ws binary
```

### Edge Cases

- A wait for a reset that ends: the stops of this run are looked at again before the next song; a wait never clears a STOP, a PAUSE, a withdrawn consent, Offline or
  a changed model.
- A held or unsaved reply together with the song's own weekly limit and `--wait-for-reset`: the run stops with `factory.weekly_limit` and does not wait.

- The record itself cannot be written either: the stop of today (:1490, "the record could not be rewritten") still holds.
- A weekly, credit or login stop of the same cell (its reply refused for that reason and a file unsaved): the run stops at once with the unsaved stop, and when the
  cell's refusal is read the run's code becomes that stop's own code (`factory.weekly_limit`, `factory.credit_limit`, `factory.login`), as MG-3930 and
  docs/cli/README.md:1162-1163 say. No send starts in between: the run is stopped from the first moment.
- A session-limit or model-limit refusal of the same cell: the code stays `factory.reply_unsaved` (README.md:1162).
- A Claude Code check refusal (`factory.claude_check`) or an unknown limit (`factory.spend_refusal`) of the same cell: the code stays
  `factory.reply_unsaved`; only weekly, credit and login keep their own code, as the page says (README.md:1162-1163, unchanged).
- A weekly, credit or login stop set before by another job: it is kept; the unsaved stop does not replace it.
- A pause set by another worker: the unsaved stop wins, as today (:1548).
- An interleaved plan: it stops with the same code (MG-3930).
- The reply came without text: nothing is unsaved; nothing changes.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: As soon as a file of a reply could not be stored, the factory MUST stop the run (`factory.reply_unsaved`, exit code 5) at once, so that every job sees
  the stop, before the song's record is finished and before the usage reading after the song.
- **FR-007**: The rule MUST hold for every file of a reply that MG-3930 collects (`reply.txt`, `joined.txt`, each `reply-N.txt`, `stream.jsonl`); the usage reading
  after the held song still settles its receipt after the stop is set.
- **FR-002**: No send MAY start after FR-001, whatever the number of jobs and however long the after-send read takes.
- **FR-003**: Sends already under way MUST finish and be stored as today; the held cell's text stays in its record (MG-3930).
- **FR-004**: The stop MUST be written as a new event kind `reply_unsaved` (cell, attempt, state `stopped`, the file) in `events.log` before the usage reading after
  the song starts; the printed line and the record are those of MG-3930. Today the code reaches `events.log` only in the cell's `end` event.
- **FR-005**: A weekly, credit or login stop keeps its own code, as MG-3930 FR-003 says: when the same cell's refusal is one of these, its code replaces
  `factory.reply_unsaved` once it is read (the run stays stopped throughout); one set before by another job is never replaced.
- **FR-006**: With one job `record.json`, `status.tsv` and the printed lines MUST be as today; `events.log` gains one `reply_unsaved` line before the cell's `end`
  line, and nothing else changes.

- **FR-008**: After every wait before a start (the usage reading, the wait for a usage reset, the check of the program) the run MUST look again at STOP, PAUSE, another
  runner, the consent, Offline, another model of an alias arm, and every stop of this run, a reply that could not be stored included. When one holds, nothing is
  sent. A stop of this run MUST be seen even while another job holds the lock for its usage reading.
- **FR-009**: A song that was booked before such a stop MUST be recorded as `refused` with `factory.run_stopping` and a next step that says that nothing was sent; it
  takes no usage reading and is sent again only by `factory rerun`. The run keeps the code of the reason.

### Tests and planted faults

| Req | Test (where it runs) | Planted fault |
|-----|------|------|
| FR-001, FR-002 | `cli.factory_unsaved_two_jobs` (new), gate, binary with the fake program, 5 s after-send read | the late stop of today (cell 3 sent) |
| FR-001, FR-002 | `core.factory_run` (extended), gate: planted subscription route, slow reading | the late stop of today |
| FR-003 | same tests: cell 2 stored, state replied | the going send cut |
| FR-004 | `core.factory_run` (extended): `reply_unsaved` line in `events.log` before the reading ends | event after the read |
| FR-005 | `core.factory_run` (extended): the same cell unsaved and refused for the weekly limit ends with `factory.weekly_limit`; a weekly stop of another job before it is kept | the early unsaved code stays and hides the weekly stop |
| FR-006 | existing `core.factory_run` unsaved cases (one job) unchanged except the one new `events.log` line | records changed |
| FR-007 | `core.factory_run` (extended): `reply.txt` blocked instead of the stream gives the same early stop; the held cell's receipt settled | the early stop for the stream only |
| FR-008, SC-004 (usage reading) | `core.factory_run` (stream, reply, weekly limit, unsettled reading; STOP, PAUSE, Offline, consent), `core.factory_model_alias` (model) | no look before the go |
| FR-008, SC-004 (reset wait) | `core.factory_reset_wait` (STOP, PAUSE, consent, Offline; right after the wait and during the next reading), `core.factory_model_alias` | no look after the wait |
| FR-008, FR-009, SC-004 (check of the program) | `core.factory_run`, `core.factory_model_alias`, `cli.factory_hold_before_start` | no last look before the start; no PAUSE look |
| SC-001 | `core.factory_run` (cell 2's send held under way): 2 sends, no cell 3; `cli.factory_unsaved_two_jobs`: no start after the `reply_unsaved` line | as FR-002 |
| SC-002 | `core.factory_run` (extended): event order | as FR-004 |
| SC-003 | existing `core.factory_run` one-job cases | as FR-006 |

### Key Entities

- **Unsaved stop**: the run stopped, code `factory.reply_unsaved`, exit 5 (as MG-3930), and the new `reply_unsaved` event.

## Success Criteria *(mandatory)*

- **SC-001**: In the planted two-job run, 0 sends start after the store failure. With cell 2's send held under way there are 2 sends in all and cell 3 is never started (test `core.factory_run`). With the real command no start follows the `reply_unsaved` line; cell 2 is sent at most once and may not start at all, because of MG-5223's second look (test `cli.factory_unsaved_two_jobs`).
- **SC-002**: The stop event comes before the end of cell 1's after-send read in 1 of 1 runs (test `core.factory_run`).
- **SC-003**: One-job runs: the existing MG-3930 cases pass unchanged (test `core.factory_run`).
- **SC-004**: For each wait of FR-008 and each reason to stop, 0 sends follow the reason (tests as in the table above).

## Assumptions

- MG-3930 (passed) is not edited; this feature makes its FR-003 hold with several jobs.
- Same place, other ids: MG-4573 (usage headroom in the same gate), MG-4574, MG-4462 (part F), MG-4563 (Run page cost column), MG-3912.
- Public page: docs/cli/README.md:1156-1163 ("A reply that cannot be stored (MG-3930)": "The run stops before the next send ...; a weekly, credit or login stop
  keeps its own code") already promises this; that sentence is not changed (FR-009 adds one after it). This feature makes the sentence true with several jobs.
- Promise texts for converge (A8): one new sentence on `factory.run_stopping` in docs/cli/README.md (FR-009), held by `cli.factory_hold_before_start`; the sentence at docs/cli/README.md:1162 names `cli.factory_unsaved_two_jobs`.
